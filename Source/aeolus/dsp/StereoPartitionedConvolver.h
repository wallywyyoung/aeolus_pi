//
// Created by Wally Young on 11/23/25.
//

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