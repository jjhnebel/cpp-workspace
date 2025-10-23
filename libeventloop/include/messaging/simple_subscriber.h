#ifndef EVENTLOOP_STUDY_INCLUDE_MESSAGING_SIMPLE_SUBSCRIBER_H_
#define EVENTLOOP_STUDY_INCLUDE_MESSAGING_SIMPLE_SUBSCRIBER_H_

#include <string>
#include <zmq.hpp>

#include "core/ievent_source.h"
#include "core/result.h"

class SimpleSubscriber : public IEventSource {
   public:
    SimpleSubscriber();
    ~SimpleSubscriber() override;

    Result Init(zmq::context_t& ctx, const std::string& address);
    Result Subscribe(const std::string& topic);

    // IEventSource interface
    std::vector<zmq::pollitem_t> GetFds() override;
    Result OnFd(const zmq::pollitem_t& item) override;

   private:
    zmq::socket_t socket_;
};

#endif
