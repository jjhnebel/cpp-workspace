#ifndef EVENTLOOP_STUDY_INCLUDE_IEVENT_SOURCE_H_
#define EVENTLOOP_STUDY_INCLUDE_IEVENT_SOURCE_H_

#include <vector>
#include <zmq.hpp>

#include "result.h"

class IEventSource {
   public:
    virtual ~IEventSource() = default;

    // Called when an FD or socket is ready
    virtual Result OnFd(const zmq::pollitem_t& item) = 0;

    // Returns the FDs/sockets to monitor
    virtual std::vector<zmq::pollitem_t> GetFds() = 0;

   protected:
    IEventSource() = default;
};

#endif  // EVENTLOOP_STUDY_INCLUDE_IEVENT_SOURCE_H_