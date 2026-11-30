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

#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>

/// Processing sample rate.
/// There are few harmonics generated, so can be set this low.
/// When upsampling, we can get away without using an interpolation filter.
struct SampleRate {
    enum : uint32_t {
        kHz44100 = 44100U,
        kHz48000 = 48000U,
    };
};

struct Channels {
    enum : uint32_t {
        Left   = 0U,
        Right  = 1U,
        Stereo = 2U,
    };
};

constexpr static uint32_t OUTPUT_CHANNELS             = Channels::Stereo;                          ///< Number of channels in output buffer.
constexpr static uint32_t SAMPLE_RATE                 = SampleRate::kHz48000;                      ///< The sample rate.
constexpr static float    SAMPLE_RATE_F               = static_cast<float>(SAMPLE_RATE);           ///< Float of sample rate.
constexpr static float    SAMPLE_RATE_R               = 1.0F / SAMPLE_RATE_F;                      ///< Float inversion of sample rate.
constexpr static uint32_t BLOCK_FRAMES                = 128U;                                      ///< Number of frames batch processed. PoT.
constexpr static uint32_t BLOCK_SAMPLES               = BLOCK_FRAMES * 2U;                         ///< Number of samples batch processed. PoT.
constexpr static uint32_t ALSA_PERIOD_FRAMES          = BLOCK_FRAMES;                              ///< ALSA period size. PoT.
constexpr static uint32_t ALSA_MINIMUM_FRAMES         = BLOCK_FRAMES;                              ///< Minimum number of frames to be available from ALSA.
constexpr static uint32_t ALSA_START_THRESHOLD_FRAMES = ALSA_PERIOD_FRAMES * 2U;                   ///< Number of frames before ALSA begins playback.
constexpr static uint32_t ALSA_BUFFER_FRAMES_SIZE     = ALSA_PERIOD_FRAMES * 4U;                   ///< Number of frames in output buffer.
constexpr static uint32_t ALSA_BUFFER_SAMPLES_SIZE    = ALSA_BUFFER_FRAMES_SIZE * OUTPUT_CHANNELS; ///< Number of samples in output buffer.
static constexpr uint32_t CACHE_LINE_BYTES            = 64U;                                       ///< Cache alignment for Raspberry Pi 4B
constexpr static float    TUNING_HZ                   = 440.0F;                                    /// mid-A tuning frequency.
static constexpr float    MAX_FRACTION_OF_SAMPLE_RATE = 0.5F - 0.05F;
static_assert(std::has_single_bit(BLOCK_FRAMES), "BLOCK_FRAMES must be a power of two.");