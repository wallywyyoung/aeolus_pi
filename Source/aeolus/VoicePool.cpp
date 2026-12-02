#include "VoicePool.h"
#include "RealtimeHelpers.h"

VoicePool::VoicePool() {
    freeVoices.reserve(MAX_VOICES);
    for (auto &voice : pool) {
        freeVoices.push_back(&voice);
    }
    cleaner = std::thread([this] { clear(); });
#ifdef LINUX
    constexpr auto CLEANER_THREAD_PRIORITY = 50;
    if (const auto realtime = makeRealtime(cleaner.native_handle(), "aeolus-voices", CLEANER_THREAD_PRIORITY, false); !realtime) {
        stop();
        throw std::runtime_error(realtime.error());
    }
#endif
}

VoicePool::~VoicePool() {
    stop();
}

Voice *VoicePool::getVoice(const std::shared_ptr<StaticPipe> &pipeWave, const float outputGain, const float chiffGain, const uint32_t stopIndex) {
    for (Voice *voice{}; cleared.pop(voice);) {
        freeVoices.push_back(voice);
    }
    if (freeVoices.empty()) {
        return nullptr;
    }
    const auto voice = freeVoices.back();
    freeVoices.pop_back();
    voice->init(pipeWave, outputGain, chiffGain, stopIndex);
    ++inUse;
    return voice;
}

void VoicePool::releaseVoice(Voice *&voice) {
    used.push(voice);
    --inUse;
    wake.release();
}

size_t VoicePool::activeCount() const noexcept {
    return inUse;
}

void VoicePool::clear() {
    while (true) {
        wake.acquire();
        if (!clearing) {
            return;
        }
        for (Voice *voice{}; used.pop(voice);) {
            voice->clearDelayLines();
            cleared.push(voice);
        }
    }
}

void VoicePool::stop() {
    clearing = false;
    wake.release();
    cleaner.join();
}