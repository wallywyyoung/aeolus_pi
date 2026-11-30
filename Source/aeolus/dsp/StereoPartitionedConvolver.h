// ----------------------------------------------------------------------------
//
//  Copyright (C) 2026 Wally Young <wallywyyoung@users.noreply.github.com>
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

#include "aeolus/IR.h"
#include <arm_math.h>
#include <array>
#include <atomic>
#include <memory>
#include <semaphore>
#include <span>
#include <thread>
#include <vector>

class StereoPartitionedConvolver {
  public:
    constexpr static uint32_t PARTITION_FRAMES = BLOCK_FRAMES;
    using ChannelsReadOnly                     = std::array<std::span<const float>, OUTPUT_CHANNELS>;
    using ChannelsWriteable                    = std::array<std::span<float>, OUTPUT_CHANNELS>;

    StereoPartitionedConvolver() = default;
    ~StereoPartitionedConvolver();
    StereoPartitionedConvolver(const StereoPartitionedConvolver &)            = delete;
    StereoPartitionedConvolver &operator=(const StereoPartitionedConvolver &) = delete;

    void init(const IR &ir, const std::vector<uint32_t> &partitionFrames = { PARTITION_FRAMES, 512U, 2048U }, float trimDecibels = -60.0F, bool useWorkerThread = true);
    void process(ChannelsWriteable inputOutput);

    [[nodiscard]] uint64_t getLateBlocks() const {
        return lateBlocks.load(std::memory_order_relaxed);
    }

  private:
    struct PartitionLevel {
        static constexpr uint64_t SLOTS = 4U;
        struct ChannelBuffers {
            std::vector<float> inputSpectrumHistory{};
            std::vector<float> irSpectrum{};
            std::vector<float> overlap{};
            std::vector<float> accumulated{};
            std::vector<float> pending{};
            std::vector<float> ready{};
        };
        uint32_t                                    partitionFrames{ 0 };
        uint32_t                                    startFrame{ 0 };
        uint32_t                                    numberPartitions{ 0 };
        uint32_t                                    historyIndex{ 0 };
        std::array<ChannelBuffers, OUTPUT_CHANNELS> channelBuffers{};
        std::vector<float>                          temp{};
        std::vector<float>                          timeDomain{};
        std::vector<float>                          fftScratch{};
        std::atomic<uint64_t>                       submitted{};
        std::atomic<uint64_t>                       completed{};
        arm_rfft_fast_instance_f32                  fft{};

        void init(std::array<const float *, OUTPUT_CHANNELS> channels, uint32_t endFrame);
        void process(ChannelsReadOnly in, ChannelsWriteable out);
        void processNext();
    };

    void work();
    void stop();

    static_assert(PARTITION_FRAMES * sizeof(float) % CACHE_LINE_BYTES == 0);
    alignas(CACHE_LINE_BYTES) std::array<std::array<float, PARTITION_FRAMES>, OUTPUT_CHANNELS> inTemp{};

    std::vector<std::unique_ptr<PartitionLevel>> levels{};
    uint64_t                                     frameTime{ 0U };
    std::atomic<uint64_t>                        lateBlocks{ 0U };
    bool                                         onWorkerThread{ false };
    std::thread                                  worker;
    std::atomic<bool>                            working{ false };
    std::counting_semaphore<>                    wake{ 0 };
};