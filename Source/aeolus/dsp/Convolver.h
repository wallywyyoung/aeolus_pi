//
// Created by Wally Young on 11/22/25.
//

#pragma once

#include "StereoPartitionedConvolver.h"
#include "aeolus/IR.h"

class Convolver {
    StereoPartitionedConvolver stereoPartitionedConvolver;

  public:
    void init(const IR &ir) {
        stereoPartitionedConvolver.init(ir);
    }

    void process(float *left, float *right) {
        stereoPartitionedConvolver.process({
            std::span{ left,  StereoPartitionedConvolver::PARTITION_FRAMES },
            std::span{ right, StereoPartitionedConvolver::PARTITION_FRAMES }
        });
    }
};
