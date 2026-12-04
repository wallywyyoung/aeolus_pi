#include "VoicePool.h"

VoicePool::VoicePool() {
    freeVoices.reserve(MAX_VOICES);
    for (auto &voice : pool) {
        freeVoices.push_back(&voice);
    }
}

Voice *VoicePool::getVoice(const std::shared_ptr<StaticPipe> &pipeWave, const float outputGain, const float chiffGain, const uint32_t stopIndex) {
    for (Voice *voice{}; cleared.pop(voice);) {
        freeVoices.push_back(voice);
    }
    if (freeVoices.empty()) {
        return nullptr;
    }
    const auto voice = freeVoices.back();
    freeVoices.pop_back();
    voice->init(pipeWave, outputGain, chiffGain, stopIndex);
    ++inUse;
    return voice;
}

void VoicePool::releaseVoice(Voice *&voice) {
    used.push(voice);
    --inUse;
    cleaner.wake();
}

size_t VoicePool::activeCount() const noexcept {
    return inUse;
}

void VoicePool::clear() {
    for (Voice *voice{}; used.pop(voice);) {
        voice->clearDelayLines();
        cleared.push(voice);
    }
}
