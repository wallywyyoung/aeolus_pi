//
// Created by Wally Young on 12/2/26.
//

#include "DivisionRenderer.h"

void DivisionRenderer::render(std::span<const std::shared_ptr<Division>> divisions, const StaticAudioBuffer<BLOCK_FRAMES, 1U> &tremulant, float (&out)[BLOCK_SAMPLES]) {
    std::array<size_t, MAX_DIVISIONS> voiceCounts{};
    for (auto index = 0UZ; index < divisions.size(); ++index) {
        voiceCounts[index] = divisions[index]->getActiveVoiceCount();
    }
    helperDivisions = shareOut(std::span{ voiceCounts }.first(divisions.size()), HELPER_MINIMUM_VOICES);
    if (helperDivisions != 0U) {
        blockDivisions = divisions;
        blockTremulant = &tremulant;
        helper.wake();
    }
    for (auto index = 0UZ; index < divisions.size(); ++index) {
        if ((helperDivisions >> index & 1U) == 0U) {
            renderLanes[0U].render(*divisions[index], tremulant, out);
        }
    }
    if (helperDivisions != 0U) {
        helper.join();
        arm_add_f32(out, helperMix, out, BLOCK_SAMPLES);
    }
}

uint32_t DivisionRenderer::shareOut(std::span<const size_t> voiceCounts, size_t minimumHelperVoices) {
    std::array<size_t, MAX_DIVISIONS> byVoices{};
    for (auto index = 0UZ; index < voiceCounts.size(); ++index) {
        byVoices[index] = index;
    }
    std::sort(byVoices.begin(), byVoices.begin() + static_cast<std::ptrdiff_t>(voiceCounts.size()), [&](const size_t a, const size_t b) {
        return voiceCounts[a] > voiceCounts[b];
    });
    uint32_t helperMask   = 0U;
    size_t   audioVoices  = 0U;
    size_t   helperVoices = 0U;
    for (const auto index : std::span{ byVoices }.first(voiceCounts.size())) {
        if (audioVoices <= helperVoices) {
            audioVoices += voiceCounts[index];
        } else {
            helperVoices += voiceCounts[index];
            helperMask |= 1U << index;
        }
    }
    return helperVoices < minimumHelperVoices ? 0U : helperMask;
}

void DivisionRenderer::Lane::render(Division &division, const StaticAudioBuffer<BLOCK_FRAMES, 1> &tremulantFrameBuffer, float *mix) {
    if (!division.render(divisionBuffer, voiceBuffer)) {
        return;
    }
    division.modulate(divisionBuffer, tremulantFrameBuffer);
    arm_add_f32(mix, divisionBuffer.getReadPointer(0), mix, BLOCK_FRAMES);
    arm_add_f32(mix + BLOCK_FRAMES, divisionBuffer.getReadPointer(1), mix + BLOCK_FRAMES, BLOCK_FRAMES);
}

void DivisionRenderer::renderHelperShare() {
    arm_fill_f32(0.0F, helperMix, BLOCK_SAMPLES);
    for (auto index = 0UZ; index < blockDivisions.size(); ++index) {
        if ((helperDivisions >> index & 1U) != 0U) {
            renderLanes[1U].render(*blockDivisions[index], *blockTremulant, helperMix);
        }
    }
}
