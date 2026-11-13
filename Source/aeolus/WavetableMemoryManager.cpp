//
// Created by Wally Young on 11/14/25.
//

#include "aeolus/WavetableMemoryManager.h"
#include <cassert>

alignas(CACHE_LINE_BYTES) float WavetableMemoryManager::wavetables[WAVETABLE_MEMORY_FLOATS];
size_t WavetableMemoryManager::unusedIndex = 0;
std::mutex WavetableMemoryManager::mutex;

float *WavetableMemoryManager::allocateWavetable(const size_t wavetableSize) {
    std::lock_guard lock(mutex);
    assert(unusedIndex + wavetableSize < WAVETABLE_MEMORY_FLOATS);
    auto *wavetable = &wavetables[unusedIndex];
    unusedIndex += (wavetableSize + CACHE_LINE_FLOATS - 1) & ~(CACHE_LINE_FLOATS - 1);
    return wavetable;
}
