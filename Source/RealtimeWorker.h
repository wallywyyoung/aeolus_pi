#pragma once

#include <atomic>
#include <functional>
#include <semaphore>
#include <string>
#include <thread>

class RealtimeWorker {
  public:
    RealtimeWorker(std::string name, int priority, std::function<void()> job);
    ~RealtimeWorker();
    RealtimeWorker(const RealtimeWorker &)            = delete;
    RealtimeWorker &operator=(const RealtimeWorker &) = delete;
    void            wake() noexcept;
    void            join() noexcept;

  private:
    void run();
    void stop();

    std::function<void()>     job;
    std::counting_semaphore<> wakes{ 0 };
    std::atomic<bool>         running{ true };
    uint64_t                  woken{ 0U };
    std::atomic<uint64_t>     done{ 0U };
    std::thread               thread;
};
