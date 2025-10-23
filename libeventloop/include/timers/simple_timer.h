#ifndef EVENTLOOP_STUDY_INCLUDE_SIMPLE_TIMER_H_
#define EVENTLOOP_STUDY_INCLUDE_SIMPLE_TIMER_H_

#include <chrono>
#include <vector>
#include <zmq.hpp>

#include "core/ievent_source.h"
#include "core/result.h"

class EventLoop;

class SimpleTimer : public IEventSource {
   public:
    enum class StopAction { kNone, kStopTimer, kStopLoop };

    struct Config {
        unsigned int interval_ms = 1000;
        int max_count = 0;  // 0 = infinite
        StopAction stop_action = StopAction::kStopTimer;
        bool track_intervals = false;  // Enable timing measurements
        bool verbose = false;          // Enable detailed output
    };

    explicit SimpleTimer(EventLoop* loop = nullptr);
    ~SimpleTimer() override;

    Result Init(const Config& config);
    Result Init(unsigned int interval_ms, int max_count = 0,
                StopAction action = StopAction::kStopTimer);

    Result Stop() const;

    // Getters for monitoring
    [[nodiscard]] int GetCount() const {
        return count_;
    }
    [[nodiscard]] uint64_t GetTotalExpirations() const {
        return total_expirations_;
    }
    [[nodiscard]] uint64_t GetMissedExpirations() const {
        return missed_expirations_;
    }

    std::vector<zmq::pollitem_t> GetFds() override;
    Result OnFd(const zmq::pollitem_t& item) override;

   protected:
    int fd_;
    Config config_;
    int max_count_;

   private:
    int count_;
    uint64_t total_expirations_;
    uint64_t missed_expirations_;
    StopAction stop_action_;
    EventLoop* loop_;
    std::chrono::steady_clock::time_point last_fire_time_;

    Result HandleExpirations(uint64_t expirations);
    void LogTiming(uint64_t expirations);
    Result ApplyStopAction();
};

#endif  // EVENTLOOP_STUDY_INCLUDE_SIMPLE_TIMER_H_
