#ifndef EVENTLOOP_STUDY_INCLUDE_EVENT_LOOP_H_
#define EVENTLOOP_STUDY_INCLUDE_EVENT_LOOP_H_

#include <unordered_map>
#include <vector>
#include <zmq.hpp>

#include "istoppable.h"
#include "result.h"

class IEventSource;

class EventLoop : public IStoppable {
   public:
    EventLoop();

    Result AddEventSource(IEventSource& source);
    Result RemoveEventSource(IEventSource& source);

    // Main event loop
    Result Run();

    // Single poll cycle
    Result Poll(bool wait = true);

    // Stop the loop
    void Stop() override;

   private:
    std::unordered_map<int, IEventSource*> fd_map_;
    std::unordered_map<void*, IEventSource*> socket_map_;
    std::vector<zmq::pollitem_t> poll_items_;
    bool stop_;
};

#endif  // EVENTLOOP_STUDY_INCLUDE_EVENT_LOOP_H_