//
// Created by Wally Young on 11/22/25.
//

#pragma once

#include "StereoPartitionedConvolver.h"
#include "aeolus/IR.h"

class Convolver {
    StereoPartitionedConvolver stereoPartitionedConvolver;
    std::array<float, PROCESS_FRAMES_SIZE> leftFir{}, rightFir{};

public:
    void init(const IR& ir) {
        stereoPartitionedConvolver.init(ir);
    }

    void process(float *left, float *right) {
        stereoPartitionedConvolver.process(left, right);
    }
};
