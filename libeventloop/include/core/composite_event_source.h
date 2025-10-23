#ifndef EVENTLOOP_STUDY_INCLUDE_CORE_COMPOSITE_EVENT_SOURCE_H_
#define EVENTLOOP_STUDY_INCLUDE_CORE_COMPOSITE_EVENT_SOURCE_H_

#include <unordered_map>
#include <vector>
#include <zmq.hpp>

#include "core/ievent_source.h"
#include "core/result.h"

class CompositeEventSource : public IEventSource {
   public:
    CompositeEventSource() = default;

    Result AddChild(IEventSource& child);
    Result RemoveChild(IEventSource& child);

    // IEventSource interface
    std::vector<zmq::pollitem_t> GetFds() override;
    Result OnFd(const zmq::pollitem_t& item) override;

   private:
    std::vector<zmq::pollitem_t> items_;
    std::unordered_map<int, IEventSource*> fd_map_;
    std::unordered_map<void*, IEventSource*> socket_map_;
};

#endif