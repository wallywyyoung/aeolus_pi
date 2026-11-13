//
// Created by Wally Young on 11/23/25.
//

#pragma once

#include <arm_math.h>
#include <array>
#include <vector>
#include "aeolus/IR.h"

class StereoPartitionedConvolver {
public:
    constexpr static size_t PARTITION_FRAMES = BLOCK_FRAMES;
    void init(const IR& ir);
    void process(float* left, float* right);
private:
    size_t irFrames{ 0 }, numberPartitions{ 0 }, historyIndex{ 0 };
    std::vector<std::array<float, PARTITION_FRAMES * 2>> leftInputSpectrumHistory{}, rightInputSpectrumHistory{}, leftIRSpectrum{}, rightIRSpectrum{};
    std::array<float, PARTITION_FRAMES * 2> leftOverlap{}, rightOverlap{}, leftBuffer{}, rightBuffer{};
    arm_rfft_fast_instance_f32 leftFFT{}, rightFFT{};
    std::array<float, PARTITION_FRAMES * 4> fftScratch{};
};