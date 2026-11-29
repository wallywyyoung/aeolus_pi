#pragma once

#ifdef LINUX

#include <expected>
#include <format>
#include <fstream>
#include <pthread.h>
#include <string>
#include <system_error>

inline std::expected<void, std::string> makeRealtime(const pthread_t thread, const std::string &threadName, const int threadPriority, const bool isolateCpu) {
    pthread_setname_np(thread, threadName.c_str());
    if (isolateCpu) {
        std::ifstream isolatedCpus("/sys/devices/system/cpu/isolated");
        if (size_t cpu{}; isolatedCpus >> cpu) {
            cpu_set_t pinCpu;
            CPU_ZERO(&pinCpu);
            CPU_SET(cpu, &pinCpu);
            if (const auto error = pthread_setaffinity_np(thread, sizeof(pinCpu), &pinCpu); error != 0) {
                return std::unexpected(std::format("Could not pin {} to CPU {}: {}", threadName, cpu, std::generic_category().message(error)));
            }
        }
    }
    sched_param schedulingParameters{ .sched_priority = threadPriority };
    if (const auto error = pthread_setschedparam(thread, SCHED_FIFO, &schedulingParameters); error != 0) {
        return std::unexpected(std::format("Could not switch {} to SCHED_FIFO: {}", threadName, std::generic_category().message(error)));
    }
    return {};
}

#endif
