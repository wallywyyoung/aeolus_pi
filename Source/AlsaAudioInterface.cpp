// ----------------------------------------------------------------------------
//
//  Copyright (C) 2025 Wally Young <wallywyyoung@users.noreply.github.com>
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation; either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
// ----------------------------------------------------------------------------

#ifdef LINUX

#include "AlsaAudioInterface.h"

#include "RealtimeHelpers.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <algorithm>
#include <alsa/asoundlib.h>
#include <cmath>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <optional>
#include <sys/mman.h>

namespace {
struct MixerControl {
    snd_mixer_t      *handle{ nullptr };
    snd_mixer_elem_t *element{ nullptr };
    MixerControl(const std::string &deviceName, const std::string &controlName) {
        if (snd_mixer_open(&handle, 0) < 0 || snd_mixer_attach(handle, deviceName.c_str()) < 0 || snd_mixer_selem_register(handle, nullptr, nullptr) < 0 || snd_mixer_load(handle) < 0) {
            return;
        }

        snd_mixer_selem_id_t *sid{ nullptr };
        snd_mixer_selem_id_alloca(&sid);
        snd_mixer_selem_id_set_index(sid, 0);
        snd_mixer_selem_id_set_name(sid, controlName.c_str());

        element = snd_mixer_find_selem(handle, sid);
        if (!element || !snd_mixer_selem_has_playback_volume(element)) {
            element = nullptr;
            return;
        }
    }
    ~MixerControl() {
        if (handle != nullptr) {
            snd_mixer_close(handle);
        }
    }
    MixerControl(const MixerControl &)            = delete;
    MixerControl &operator=(const MixerControl &) = delete;
};
} // namespace

AlsaAudioInterface::AlsaAudioInterface(std::function<void(float (&out)[BLOCK_SAMPLES])> processAudio)
    : audioThreadObjects{ processAudio } {
    std::ifstream stream(CONFIG_FILE);
    auto          config             = nlohmann::json::parse(stream);
    auto          playbackDeviceName = config.at("playbackDeviceName").get<std::string>();
    mixerDeviceName                  = config.at("mixerDeviceName").get<std::string>();
    mixerDeviceElement               = config.at("mixerDeviceId").get<std::string>();
    initAudio(playbackDeviceName);
    if (mlockall(MCL_CURRENT | MCL_FUTURE | MCL_ONFAULT) != 0) {
        throw std::runtime_error("mlockall failed: page faults may interrupt");
    }
    beginPlayback();
}

AlsaAudioInterface::~AlsaAudioInterface() {
    endPlayback();
}

std::optional<long> AlsaAudioInterface::getVolumeMillibel() const {
    const auto mixer = MixerControl{ mixerDeviceName, mixerDeviceElement };
    if (mixer.element == nullptr) {
        return std::nullopt;
    }

    long actualDB{ 0L };
    if (snd_mixer_selem_get_playback_dB(mixer.element, SND_MIXER_SCHN_FRONT_LEFT, &actualDB) < 0) {
        return std::nullopt;
    }

    return actualDB;
}

std::optional<long> AlsaAudioInterface::setVolumeMillibel(const long millibel) {
    const auto mixer = MixerControl{ mixerDeviceName, mixerDeviceElement };
    if (mixer.element == nullptr) {
        return std::nullopt;
    }

    long minDB = 0L;
    long maxDB = 0L;
    if (snd_mixer_selem_get_playback_dB_range(mixer.element, &minDB, &maxDB) < 0) {
        return std::nullopt;
    }

    const long targetDB = std::clamp(millibel, minDB, maxDB);
    long       actualDB{ 0L };
    if (snd_mixer_selem_set_playback_dB_all(mixer.element, targetDB, -1) < 0 || snd_mixer_selem_get_playback_dB(mixer.element, SND_MIXER_SCHN_FRONT_LEFT, &actualDB) < 0) {
        return std::nullopt;
    }
    return actualDB;
}

std::optional<std::pair<long, long>> AlsaAudioInterface::getVolumeRangeMillibel() {
    const auto mixer = MixerControl{ mixerDeviceName, mixerDeviceElement };
    if (mixer.element == nullptr) {
        return std::nullopt;
    }

    long minDB = 0L;
    long maxDB = 0L;
    if (snd_mixer_selem_get_playback_dB_range(mixer.element, &minDB, &maxDB) < 0) {
        return std::nullopt;
    }
    return std::pair{ minDB, maxDB };
}

static void AlsaErrorChecker(const int error, const std::string &method) {
    if (error < 0) {
        throw std::runtime_error(method + " failed: " + static_cast<std::string>(snd_strerror(error)));
    }
}

void AlsaAudioInterface::initAudio(const std::string &deviceName) {
    AlsaErrorChecker(snd_pcm_open(&audioThreadObjects.playback, deviceName.c_str(), SND_PCM_STREAM_PLAYBACK, 0), "snd_pcm_open");

    snd_pcm_hw_params_t *hwParams{};
    AlsaErrorChecker(snd_pcm_hw_params_malloc(&hwParams), "snd_pcm_hw_params_malloc");
    AlsaErrorChecker(snd_pcm_hw_params_any(audioThreadObjects.playback, hwParams), "snd_pcm_hw_params_any");

#if DEBUG
    snd_output_t *output;
    AlsaErrorChecker(snd_output_stdio_attach(&output, stdout, 0), "snd_output_stdio_attach");
    snd_pcm_hw_params_dump(hwParams, output);
    snd_output_close(output);
#endif

    AlsaErrorChecker(snd_pcm_hw_params_set_access(audioThreadObjects.playback, hwParams, SND_PCM_ACCESS_RW_INTERLEAVED), "snd_pcm_hw_params_set_access");
    AlsaErrorChecker(snd_pcm_hw_params_set_format(audioThreadObjects.playback, hwParams, static_cast<snd_pcm_format_t>(SAMPLE_FORMAT)), "snd_pcm_hw_params_set_format");
    auto sampleRate = static_cast<unsigned int>(SAMPLE_RATE);
    AlsaErrorChecker(snd_pcm_hw_params_set_rate_near(audioThreadObjects.playback, hwParams, &sampleRate, nullptr), "snd_pcm_hw_params_set_rate_near");
    assert(sampleRate == SAMPLE_RATE);
    AlsaErrorChecker(snd_pcm_hw_params_set_channels(audioThreadObjects.playback, hwParams, OUTPUT_CHANNELS), "snd_pcm_hw_params_set_channels");
    snd_pcm_uframes_t periodFrames    = ALSA_PERIOD_FRAMES;
    auto              periodDirection = 0;
    AlsaErrorChecker(snd_pcm_hw_params_set_period_size_near(audioThreadObjects.playback, hwParams, &periodFrames, &periodDirection), "snd_pcm_hw_params_set_period_size_near");
    assert(periodFrames == ALSA_PERIOD_FRAMES);
    AlsaErrorChecker(snd_pcm_hw_params_set_buffer_size(audioThreadObjects.playback, hwParams, ALSA_BUFFER_FRAMES_SIZE), "snd_pcm_hw_params_set_buffer_size");
    AlsaErrorChecker(snd_pcm_hw_params(audioThreadObjects.playback, hwParams), "snd_pcm_hw_params");
    snd_pcm_hw_params_free(hwParams);

    snd_pcm_sw_params_t *swParams{};
    AlsaErrorChecker(snd_pcm_sw_params_malloc(&swParams), "snd_pcm_sw_params_malloc");
    AlsaErrorChecker(snd_pcm_sw_params_current(audioThreadObjects.playback, swParams), "snd_pcm_sw_params_current");
    AlsaErrorChecker(snd_pcm_sw_params_set_start_threshold(audioThreadObjects.playback, swParams, ALSA_START_THRESHOLD_FRAMES), "snd_pcm_sw_params_set_start_threshold");
    AlsaErrorChecker(snd_pcm_sw_params_set_avail_min(audioThreadObjects.playback, swParams, ALSA_MINIMUM_FRAMES), "snd_pcm_sw_params_set_avail_min");
    AlsaErrorChecker(snd_pcm_sw_params(audioThreadObjects.playback, swParams), "snd_pcm_sw_params");
    snd_pcm_sw_params_free(swParams);

    AlsaErrorChecker(snd_pcm_nonblock(audioThreadObjects.playback, 1), "snd_pcm_nonblock");
    AlsaErrorChecker(snd_pcm_prepare(audioThreadObjects.playback), "snd_pcm_prepare");

    std::array<uint8_t, ALSA_PERIOD_FRAMES * 3 * OUTPUT_CHANNELS> buffer;
    buffer.fill(0);
    snd_pcm_writei(audioThreadObjects.playback, &buffer[0], ALSA_PERIOD_FRAMES);
}

void AlsaAudioInterface::beginPlayback() {
    constexpr auto AUDIO_THREAD_PRIORITY = 80;
    audioThreadObjects.runningAudio      = true;
    audioThread                          = std::thread(&audioHandler, &audioThreadObjects);
    if (const auto realtime = makeRealtime(audioThread.native_handle(), "aeolus-audio", AUDIO_THREAD_PRIORITY, true); !realtime) {
        endPlayback();
        throw std::runtime_error(realtime.error());
    }
}

void AlsaAudioInterface::audioHandler(const AudioThreadObjects *a) {
    constexpr auto AUDIO_WAIT_TIMEOUT_MILLISECONDS = 100;
    SimdUtilities::enableFlushToZero();
    snd_pcm_sframes_t                        available, written;
    alignas(CACHE_LINE_BYTES) static float   fBuffer[BLOCK_SAMPLES];
    alignas(CACHE_LINE_BYTES) static uint8_t oBuffer[BLOCK_SAMPLES * 3];
    do {
        available = snd_pcm_avail_update(a->playback);
        if (available < 0) {
            std::cerr << "snd_pcm_avail_update error: " << snd_strerror(static_cast<int>(available)) << std::endl;
            AlsaErrorChecker(snd_pcm_recover(a->playback, static_cast<int>(available), 1), "snd_pcm_recover");
            continue;
        }
        if (available < BLOCK_FRAMES) {
            snd_pcm_wait(a->playback, AUDIO_WAIT_TIMEOUT_MILLISECONDS);
            continue;
        }

        a->processAudio(fBuffer);
        SimdUtilities::convertF32NonInterleavedToS24Interleaved(fBuffer, oBuffer);
        written = snd_pcm_writei(a->playback, oBuffer, BLOCK_FRAMES);

        if (written < 0) {
            std::cerr << "snd_pcm_writei failed: " << snd_strerror(static_cast<int>(written)) << std::endl;
            AlsaErrorChecker(snd_pcm_recover(a->playback, static_cast<int>(written), 1), "snd_pcm_recover");
            continue;
        }

        if (written != BLOCK_FRAMES) {
            std::cerr << "Partial number of frames written." << std::endl;
        }
    } while (a->runningAudio);
    SimdUtilities::disableFlushToZero();
}

void AlsaAudioInterface::endPlayback() {
    audioThreadObjects.runningAudio = false;
    if (audioThread.joinable()) {
        audioThread.join();
    }
    snd_pcm_drain(audioThreadObjects.playback);
    snd_pcm_close(audioThreadObjects.playback);
}

#endif
