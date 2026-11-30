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

#include "StereoPartitionedConvolver.h"
#include "RealtimeHelpers.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <algorithm>
#include <arm_neon.h>
#include <cassert>
#include <cmath>
#include <stdexcept>

static void multiplyAccumulatePackedSpectra(const float *a, const float *b, float *accumulated, const size_t size) {
    accumulated[0] += a[0] * b[0];
    accumulated[1] += a[1] * b[1];
    size_t i = 2U;
    for (; i + 8U <= size; i += 8U) {
        const auto x = vld2q_f32(a + i);
        const auto h = vld2q_f32(b + i);
        auto       y = vld2q_f32(accumulated + i);
        y.val[0]     = vfmsq_f32(vfmaq_f32(y.val[0], x.val[0], h.val[0]), x.val[1], h.val[1]);
        y.val[1]     = vfmaq_f32(vfmaq_f32(y.val[1], x.val[0], h.val[1]), x.val[1], h.val[0]);
        vst2q_f32(accumulated + i, y);
    }
    for (; i < size; i += 2) {
        accumulated[i] += a[i] * b[i] - a[i + 1] * b[i + 1];
        accumulated[i + 1] += a[i] * b[i + 1] + a[i + 1] * b[i];
    }
}

static uint32_t trimmedFrames(const IR &ir, const float decibels) {
    const auto frames = ir.getNumberFrames();
    if (decibels >= 0.0F || frames == 0U) {
        return frames;
    }
    std::vector<double> remaining(frames + 1U, 0.0);
    for (auto frame = frames; frame-- > 0U;) {
        remaining[frame] = remaining[frame + 1U];
        for (auto channel = 0U; channel < ir.getNumChannels(); ++channel) {
            const auto sample = static_cast<double>(ir.getReadPointer(channel)[frame]);
            remaining[frame] += sample * sample;
        }
    }
    const auto threshold = remaining[0] * std::pow(10.0, static_cast<double>(decibels) / 10.0);
    auto       kept      = frames;
    while (kept > 1U && remaining[kept - 1U] < threshold) {
        --kept;
    }
    return kept;
}

StereoPartitionedConvolver::~StereoPartitionedConvolver() {
    stop();
}

void StereoPartitionedConvolver::init(const IR &ir, const std::vector<uint32_t> &partitionFrames, const float trimDecibels, const bool useWorkerThread) {
    assert(!partitionFrames.empty() && partitionFrames.front() == PARTITION_FRAMES);
    assert(ir.getNumChannels() == OUTPUT_CHANNELS);
    stop();
    const auto irFrames = trimmedFrames(ir, trimDecibels);
    onWorkerThread      = useWorkerThread;
    frameTime           = 0U;
    levels.clear();
    for (auto i = 0UZ; i < partitionFrames.size(); ++i) {
        const auto startFrame = i == 0U ? 0U : partitionFrames[i] * 2U;
        if (i > 0U && startFrame >= irFrames) {
            break;
        }
        auto level             = std::make_unique<PartitionLevel>();
        level->partitionFrames = partitionFrames[i];
        level->startFrame      = startFrame;
        level->init({ ir.getReadPointer(0), ir.getReadPointer(1) }, i + 1U < partitionFrames.size() ? std::min(partitionFrames[i + 1U] * 2U, irFrames) : irFrames);
        levels.push_back(std::move(level));
    }
    if (onWorkerThread && levels.size() > 1U) {
        working = true;
        worker  = std::thread([this] { work(); });
#ifdef LINUX
        constexpr auto REVERB_THREAD_PRIORITY = 60;
        if (const auto realtime = makeRealtime(worker.native_handle(), "aeolus-reverb", REVERB_THREAD_PRIORITY, false); !realtime) {
            stop();
            throw std::runtime_error(realtime.error());
        }
#endif
    }
}

void StereoPartitionedConvolver::process(ChannelsWriteable inputOutput) {
    const ChannelsReadOnly in = { inTemp[Channels::Left], inTemp[Channels::Right] };
    for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
        std::copy_n(inputOutput[channel].data(), PARTITION_FRAMES, inTemp[channel].data());
    }
    levels.front()->process(in, inputOutput);
    auto late = false;
    for (auto i = 1UZ; i < levels.size(); ++i) {
        auto &level = *levels[i];
        if (frameTime >= level.startFrame) {
            const auto block  = (frameTime - level.startFrame) / level.partitionFrames;
            const auto offset = static_cast<size_t>((frameTime - level.startFrame) % level.partitionFrames);
            if (level.completed.load(std::memory_order_acquire) > block) {
                const auto slot = static_cast<size_t>(block % PartitionLevel::SLOTS) * level.partitionFrames + offset;
                for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
                    arm_add_f32(inputOutput[channel].data(), level.channelBuffers[channel].ready.data() + slot, inputOutput[channel].data(), PARTITION_FRAMES);
                }
            } else {
                late = true;
            }
        }
        const auto block  = frameTime / level.partitionFrames;
        const auto offset = static_cast<size_t>(frameTime % level.partitionFrames);
        const auto slot   = static_cast<size_t>(block % PartitionLevel::SLOTS) * level.partitionFrames + offset;
        for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
            std::copy_n(inTemp[channel].data(), PARTITION_FRAMES, level.channelBuffers[channel].pending.data() + slot);
        }
        if (offset + PARTITION_FRAMES == level.partitionFrames) {
            level.submitted.store(block + 1U, std::memory_order_release);
            if (onWorkerThread) {
                wake.release();
            } else {
                level.processNext();
            }
        }
    }
    if (late) {
        lateBlocks.fetch_add(1U, std::memory_order_relaxed);
    }
    frameTime += PARTITION_FRAMES;
}

void StereoPartitionedConvolver::PartitionLevel::init(const std::array<const float *, OUTPUT_CHANNELS> channels, const uint32_t endFrame) {
    const auto size  = static_cast<size_t>(partitionFrames) * 2U;
    numberPartitions = std::max(1U, (endFrame - startFrame + partitionFrames - 1U) / partitionFrames);
    for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
        channelBuffers[channel].inputSpectrumHistory.assign(size * numberPartitions, 0.0F);
        channelBuffers[channel].irSpectrum.assign(size * numberPartitions, 0.0F);
        channelBuffers[channel].overlap.assign(partitionFrames, 0.0F);
        channelBuffers[channel].accumulated.assign(size, 0.0F);
        channelBuffers[channel].pending.assign(SLOTS * partitionFrames, 0.0F);
        channelBuffers[channel].ready.assign(SLOTS * partitionFrames, 0.0F);
    }
    temp.assign(size, 0.0F);
    timeDomain.assign(size, 0.0F);
    fftScratch.assign(size * 2U, 0.0F);
    arm_rfft_fast_init_f32(&fft, static_cast<uint16_t>(size));
    for (auto partition = 0U; partition < numberPartitions; ++partition) {
        const auto offset           = startFrame + partition * partitionFrames;
        const auto partitionSamples = offset < endFrame ? std::min(endFrame - offset, partitionFrames) : 0U;
        arm_fill_f32(0.0F, temp.data() + partitionSamples, static_cast<uint32_t>(temp.size() - partitionSamples));
        for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
            std::copy_n(channels[channel] + offset, partitionSamples, temp.begin());
            arm_rfft_fast_f32(&fft, temp.data(), channelBuffers[channel].irSpectrum.data() + partition * size, fftScratch.data(), 0);
        }
    }
    arm_fill_f32(0.0F, temp.data(), static_cast<uint32_t>(temp.size()));
}

void StereoPartitionedConvolver::PartitionLevel::process(ChannelsReadOnly in, ChannelsWriteable out) {
    const auto size = static_cast<size_t>(partitionFrames) * 2U;
    for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
        std::copy_n(in[channel].data(), partitionFrames, temp.begin());
        arm_rfft_fast_f32(&fft, temp.data(), channelBuffers[channel].inputSpectrumHistory.data() + historyIndex * size, fftScratch.data(), 0);
        arm_fill_f32(0.0F, channelBuffers[channel].accumulated.data(), static_cast<uint32_t>(size));
        for (auto partition = 0U, nHistoryAgoIndex = historyIndex; partition < numberPartitions; ++partition, nHistoryAgoIndex = nHistoryAgoIndex == 0U ? numberPartitions - 1U : nHistoryAgoIndex - 1U) {
            multiplyAccumulatePackedSpectra(channelBuffers[channel].inputSpectrumHistory.data() + nHistoryAgoIndex * size, channelBuffers[channel].irSpectrum.data() + partition * size, channelBuffers[channel].accumulated.data(), size);
        }
        arm_rfft_fast_f32(&fft, channelBuffers[channel].accumulated.data(), timeDomain.data(), fftScratch.data(), 1);
        for (auto frame = 0U; frame < partitionFrames; ++frame) {
            out[channel][frame]                    = timeDomain[frame] + channelBuffers[channel].overlap[frame];
            channelBuffers[channel].overlap[frame] = timeDomain[partitionFrames + frame];
        }
    }
    historyIndex = historyIndex + 1U == numberPartitions ? 0U : historyIndex + 1U;
}

void StereoPartitionedConvolver::PartitionLevel::processNext() {
    const auto        block = completed.load(std::memory_order_relaxed);
    const auto        slot  = static_cast<size_t>(block % SLOTS) * partitionFrames;
    ChannelsReadOnly  in;
    ChannelsWriteable out;
    for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
        in[channel]  = std::span{ channelBuffers[channel].pending }.subspan(slot, partitionFrames);
        out[channel] = std::span{ channelBuffers[channel].ready }.subspan(slot, partitionFrames);
    }
    process(in, out);
    if (submitted.load(std::memory_order_acquire) - block >= SLOTS) {
        for (auto channel = 0U; channel < OUTPUT_CHANNELS; ++channel) {
            std::fill_n(channelBuffers[channel].ready.data() + slot, partitionFrames, 0.0F);
        }
    }
    completed.store(block + 1U, std::memory_order_release);
}

void StereoPartitionedConvolver::work() {
    SimdUtilities::enableFlushToZero();
    while (true) {
        wake.acquire();
        if (!working) {
            return;
        }
        for (auto pending = true; pending;) {
            pending = false;
            for (auto i = 1UZ; i < levels.size(); ++i) {
                if (auto &level = *levels[i]; level.completed.load(std::memory_order_relaxed) < level.submitted.load(std::memory_order_acquire)) {
                    level.processNext();
                    pending = true;
                    break;
                }
            }
        }
    }
}

void StereoPartitionedConvolver::stop() {
    if (worker.joinable()) {
        working = false;
        wake.release();
        worker.join();
    }
}
