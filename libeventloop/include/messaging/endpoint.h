#ifndef EVENTLOOP_STUDY_INCLUDE_MESSAGING_ENDPOINT_H_
#define EVENTLOOP_STUDY_INCLUDE_MESSAGING_ENDPOINT_H_

#include <string>
#include <unordered_map>
#include <zmq.hpp>

#include "core/ievent_source.h"
#include "core/result.h"
#include "messaging/message_types.h"

class IMessageHandler;

class Endpoint : public IEventSource {
   public:
    Endpoint(uint32_t service_id, IMessageHandler& handler);
    ~Endpoint() override;

    // Initialize pub/sub sockets
    Result Init(zmq::context_t& ctx, const std::string& pub_addr = "tcp://127.0.0.1:5556",
                const std::string& sub_addr = "tcp://127.0.0.1:5555");

    // Send a message
    Result Send(uint32_t msg_id, const void* data, size_t size,
                uint32_t target = 0);  // 0 = broadcast

    // Send request (expects reply)
    Result SendRequest(uint32_t msg_id, const void* data, size_t size, uint32_t target);

    // Subscribe to message types
    Result Subscribe(uint32_t msg_id);
    Result Unsubscribe(uint32_t msg_id);

    // IEventSource interface
    std::vector<zmq::pollitem_t> GetFds() override;
    Result OnFd(const zmq::pollitem_t& item) override;

   private:
    uint32_t service_id_;
    IMessageHandler& handler_;

    zmq::socket_t pub_socket_;  // For sending
    zmq::socket_t sub_socket_;  // For receiving

    // Track who to reply to for request/reply pattern
    uint32_t last_requester_;

    Result HandleIncomingMessage();
};

#endif
