//
// Created by Wally Young on 11/23/25.
//

#include "StereoPartitionedConvolver.h"
#include <algorithm>

static void multiplyPackedSpectra(const float *a, const float *b, float *out) {
    const float dc      = a[0] * b[0];
    const float nyquist = a[1] * b[1];
    arm_cmplx_mult_cmplx_f32(a + 2, b + 2, out + 2, StereoPartitionedConvolver::PARTITION_FRAMES - 1);
    out[0] = dc;
    out[1] = nyquist;
}

void StereoPartitionedConvolver::init(const IR &ir) {
    irFrames           = ir.getNumberFrames();
    numberPartitions = (irFrames + PARTITION_FRAMES - 1) / PARTITION_FRAMES;
    leftInputSpectrumHistory.resize(numberPartitions);
    rightInputSpectrumHistory.resize(numberPartitions);
    leftIRSpectrum.resize(numberPartitions);
    rightIRSpectrum.resize(numberPartitions);
    arm_rfft_fast_init_f32(&leftFFT, PARTITION_FRAMES * 2);
    arm_rfft_fast_init_f32(&rightFFT, PARTITION_FRAMES * 2);
    std::array<float, PARTITION_FRAMES * 2> leftTemp{}, rightTemp{};
    const float                          *left  = ir.getReadPointer(0);
    const float                          *right = ir.getReadPointer(1);
    for (auto p = 0; p < numberPartitions; ++p) {
        const auto offset           = p * PARTITION_FRAMES;
        const auto partitionSamples = std::min(irFrames - offset, PARTITION_FRAMES);
        std::copy_n(left + offset, partitionSamples, leftTemp.begin());
        std::copy_n(right + offset, partitionSamples, rightTemp.begin());
        arm_fill_f32(0.0f, leftTemp.begin() + partitionSamples, std::distance(leftTemp.begin() + partitionSamples, leftTemp.end()));
        arm_fill_f32(0.0f, rightTemp.begin() + partitionSamples, std::distance(rightTemp.begin() + partitionSamples, rightTemp.end()));
        arm_rfft_fast_f32(&leftFFT, leftTemp.data(), leftIRSpectrum[p].data(), fftScratch.data(), 0);
        arm_rfft_fast_f32(&rightFFT, rightTemp.data(), rightIRSpectrum[p].data(), fftScratch.data(), 0);
    }
}

void StereoPartitionedConvolver::process(float *left, float *right) {
    std::array<float, PARTITION_FRAMES * 2> leftTemp{}, rightTemp{}, leftAccumulated{}, rightAccumulated{};
    std::copy_n(left, PARTITION_FRAMES, leftTemp.begin());
    std::copy_n(right, PARTITION_FRAMES, rightTemp.begin());
    arm_fill_f32(0.0f, leftTemp.begin() + PARTITION_FRAMES, std::distance(leftTemp.begin() + PARTITION_FRAMES, leftTemp.end()));
    arm_fill_f32(0.0f, rightTemp.begin() + PARTITION_FRAMES, std::distance(rightTemp.begin() + PARTITION_FRAMES, rightTemp.end()));
    arm_rfft_fast_f32(&leftFFT, leftTemp.data(), leftBuffer.data(), fftScratch.data(), 0);
    arm_rfft_fast_f32(&rightFFT, rightTemp.data(), rightBuffer.data(), fftScratch.data(), 0);
    leftInputSpectrumHistory[historyIndex]  = leftBuffer;
    rightInputSpectrumHistory[historyIndex] = rightBuffer;
    for (auto p = 0; p < numberPartitions; ++p) {
        auto nHistoryAgoIndex = (historyIndex + numberPartitions - p) % numberPartitions;
        multiplyPackedSpectra(leftInputSpectrumHistory[nHistoryAgoIndex].data(), leftIRSpectrum[p].data(), leftTemp.data());
        multiplyPackedSpectra(rightInputSpectrumHistory[nHistoryAgoIndex].data(), rightIRSpectrum[p].data(), rightTemp.data());
        for (auto i = 0; i < PARTITION_FRAMES * 2; ++i) {
            leftAccumulated[i] += leftTemp[i];
            rightAccumulated[i] += rightTemp[i];
        }
    }
    std::array<float, PARTITION_FRAMES * 2> leftTimeDomain{}, rightTimeDomain{};
    arm_rfft_fast_f32(&leftFFT, leftAccumulated.data(), leftTimeDomain.data(), fftScratch.data(), 1);
    arm_rfft_fast_f32(&rightFFT, rightAccumulated.data(), rightTimeDomain.data(), fftScratch.data(), 1);
    for (auto i = 0; i < PARTITION_FRAMES; ++i) {
        left[i]  = leftTimeDomain[i] + leftOverlap[i];
        right[i] = rightTimeDomain[i] + rightOverlap[i];
    }
    std::copy_n(leftTimeDomain.begin() + PARTITION_FRAMES, PARTITION_FRAMES, leftOverlap.begin());
    std::copy_n(rightTimeDomain.begin() + PARTITION_FRAMES, PARTITION_FRAMES, rightOverlap.begin());
    historyIndex = (historyIndex + 1) % numberPartitions;
}