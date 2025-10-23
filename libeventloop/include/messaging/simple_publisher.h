#ifndef EVENTLOOP_STUDY_INCLUDE_MESSAGING_SIMPLE_PUBLISHER_H_
#define EVENTLOOP_STUDY_INCLUDE_MESSAGING_SIMPLE_PUBLISHER_H_

#include <string>
#include <zmq.hpp>

#include "core/result.h"

class SimplePublisher {
   public:
    SimplePublisher();
    ~SimplePublisher();

    Result Init(zmq::context_t& ctx, const std::string& address);
    Result Publish(const std::string& topic, const std::string& message);

   private:
    zmq::socket_t socket_;
};

#endif
