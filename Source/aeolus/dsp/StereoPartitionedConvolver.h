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
#include <vector>

class StereoPartitionedConvolver {
  public:
    constexpr static uint32_t PARTITION_FRAMES = BLOCK_FRAMES;
    void                      init(const IR &ir);
    void                      process(float *left, float *right);

  private:
    uint32_t                                             irFrames{ 0 };
    uint32_t                                             numberPartitions{ 0 };
    uint32_t                                             historyIndex{ 0 };
    std::vector<std::array<float, PARTITION_FRAMES * 2>> leftInputSpectrumHistory{}, rightInputSpectrumHistory{}, leftIRSpectrum{}, rightIRSpectrum{};
    std::array<float, PARTITION_FRAMES * 2>              leftOverlap{}, rightOverlap{}, leftBuffer{}, rightBuffer{};
    arm_rfft_fast_instance_f32                           leftFFT{}, rightFFT{};
    std::array<float, PARTITION_FRAMES * 4>              fftScratch{};
};