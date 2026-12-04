//
// Created by Wally Young on 12/1/26.
//

#include "RealtimeWorker.h"
#include "RealtimeHelpers.h"
#include "aeolus/utilities/SimdUtilities.h"
#include <stdexcept>
#include <utility>

RealtimeWorker::RealtimeWorker([[maybe_unused]] std::string name, [[maybe_unused]] int priority, std::function<void()> job)
    : job{ std::move(job) },
      thread{ [this] { run(); } } {
#ifdef LINUX
    if (const auto realtime = makeRealtime(thread.native_handle(), name, priority, false); !realtime) {
        stop();
        throw std::runtime_error(realtime.error());
    }
#endif
}

RealtimeWorker::~RealtimeWorker() {
    if (thread.joinable()) {
        stop();
    }
}

void RealtimeWorker::wake() noexcept {
    ++woken;
    wakes.release();
}

void RealtimeWorker::join() noexcept {
    while (done.load(std::memory_order_acquire) != woken) {
#if defined(__aarch64__)
        __asm__ __volatile__("yield");
#endif
    }
}

void RealtimeWorker::run() {
    SimdUtilities::enableFlushToZero();
    while (true) {
        wakes.acquire();
        if (!running.load(std::memory_order_acquire)) {
            return;
        }
        job();
        done.fetch_add(1U, std::memory_order_release);
    }
}

void RealtimeWorker::stop() {
    running.store(false, std::memory_order_release);
    wakes.release();
    thread.join();
}
