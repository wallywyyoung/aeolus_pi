#pragma once
#include "RealtimeWorker.h"
#include "StaticAudioBuffer.h"
#include "aeolus/Division.h"
#include <cstdint>
#include <memory>
#include <span>

class DivisionRenderer {
  public:
    constexpr static size_t MAX_DIVISIONS = 32U;

    void                          render(std::span<const std::shared_ptr<Division>> divisions, const StaticAudioBuffer<BLOCK_FRAMES, 1U> &tremulant, float (&out)[BLOCK_SAMPLES]);
    [[nodiscard]] static uint32_t shareOut(std::span<const size_t> voiceCounts, size_t minimumHelperVoices);

  private:
    constexpr static int    HELPER_THREAD_PRIORITY = 79;
    constexpr static size_t HELPER_MINIMUM_VOICES  = 48U;

    struct Lane {
        StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> divisionBuffer;
        StaticAudioBuffer<BLOCK_FRAMES, OUTPUT_CHANNELS> voiceBuffer;
        void                                             render(Division &division, const StaticAudioBuffer<BLOCK_FRAMES, 1U> &tremulantFrameBuffer, float *mix);
    };

    alignas(CACHE_LINE_BYTES) float helperMix[BLOCK_SAMPLES]{};
    std::array<Lane, 2U>                       renderLanes;
    uint32_t                                   helperDivisions{ 0U };
    const StaticAudioBuffer<BLOCK_FRAMES, 1U> *blockTremulant{ nullptr };
    std::span<const std::shared_ptr<Division>> blockDivisions{};
    RealtimeWorker                             helper{ "aeolus-helper", HELPER_THREAD_PRIORITY, [this] { renderHelperShare(); } };

    void renderHelperShare();
};
