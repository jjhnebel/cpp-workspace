#include "messaging/endpoint.h"

#include <arpa/inet.h>  // For htonl/ntohl

#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

#include "messaging/imessage_handler.h"

Endpoint::Endpoint(uint32_t service_id, IMessageHandler& handler)
    : service_id_(service_id), handler_(handler), last_requester_(0) {}

Endpoint::~Endpoint() {
    if (pub_socket_.handle()) {
        pub_socket_.close();
    }
    if (sub_socket_.handle()) {
        sub_socket_.close();
    }
}

Result Endpoint::Init(zmq::context_t& ctx, const std::string& pub_addr,
                      const std::string& sub_addr) {
    try {
        // All endpoints publish to one address and subscribe to another
        pub_socket_ = zmq::socket_t(ctx, zmq::socket_type::pub);
        pub_socket_.connect(pub_addr);

        sub_socket_ = zmq::socket_t(ctx, zmq::socket_type::sub);
        sub_socket_.connect(sub_addr);

        std::cout << "Endpoint " << service_id_ << " initialized (pub: " << pub_addr
                  << ", sub: " << sub_addr << ")\n";

        // Give connections time to establish
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Endpoint init failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result Endpoint::Send(uint32_t msg_id, const void* data, size_t size, uint32_t target) {
    MessageEnvelope envelope{};
    envelope.msg_id = htonl(msg_id);
    envelope.sender_id = htonl(service_id_);
    envelope.target_id = htonl(target);
    envelope.flags = htonl(MSG_FLAG_NORMAL);

    try {
        // Send envelope then data
        pub_socket_.send(zmq::const_buffer(&envelope, sizeof(envelope)), zmq::send_flags::sndmore);
        pub_socket_.send(zmq::const_buffer(data, size), zmq::send_flags::none);
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Send failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result Endpoint::SendRequest(uint32_t msg_id, const void* data, size_t size, uint32_t target) {
    MessageEnvelope envelope{};
    envelope.msg_id = htonl(msg_id);
    envelope.sender_id = htonl(service_id_);
    envelope.target_id = htonl(target);
    envelope.flags = htonl(MSG_FLAG_REQUEST);

    // Subscribe to the reply
    Subscribe(msg_id | 0x80000000);  // Reply flag in high bit

    try {
        pub_socket_.send(zmq::const_buffer(&envelope, sizeof(envelope)), zmq::send_flags::sndmore);
        pub_socket_.send(zmq::const_buffer(data, size), zmq::send_flags::none);
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "SendRequest failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result Endpoint::Subscribe(uint32_t msg_id) {
    try {
        // Subscribe based on message ID (first 4 bytes of envelope)
        uint32_t filter = htonl(msg_id);
        sub_socket_.setsockopt(ZMQ_SUBSCRIBE, &filter, sizeof(filter));
        std::cout << "Subscribed to message " << msg_id << "\n";
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Subscribe failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result Endpoint::Unsubscribe(uint32_t msg_id) {
    try {
        uint32_t filter = htonl(msg_id);
        sub_socket_.setsockopt(ZMQ_UNSUBSCRIBE, &filter, sizeof(filter));
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Unsubscribe failed: " << e.what() << "\n";
        return kResultBad;
    }
}

std::vector<zmq::pollitem_t> Endpoint::GetFds() {
    return {{static_cast<void*>(sub_socket_), 0, ZMQ_POLLIN, 0}};
}

Result Endpoint::OnFd(const zmq::pollitem_t& item) {
    if (item.socket != static_cast<void*>(sub_socket_)) {
        return kResultBad;
    }

    std::cout << "[Endpoint " << service_id_ << "] OnFd called, checking for messages\n";
    return HandleIncomingMessage();
}

Result Endpoint::HandleIncomingMessage() {
    try {
        // Receive envelope
        MessageEnvelope envelope{};
        zmq::mutable_buffer buf(&envelope, sizeof(envelope));
        auto result = sub_socket_.recv(buf, zmq::recv_flags::dontwait);

        if (!result.has_value()) {
            std::cout << "[Endpoint " << service_id_ << "] No message available\n";
            return kResultOk;  // No message
        }

        std::cout << "[Endpoint " << service_id_ << "] Received " << result->size << " bytes\n";

        if (result->size != sizeof(envelope)) {
            std::cerr << "Partial envelope received\n";
            return kResultBad;
        }

        // Convert from network byte order
        envelope.msg_id = ntohl(envelope.msg_id);
        envelope.sender_id = ntohl(envelope.sender_id);
        envelope.target_id = ntohl(envelope.target_id);
        envelope.flags = ntohl(envelope.flags);

        // Check if it's for us (0 = broadcast)
        if (envelope.target_id != 0 && envelope.target_id != service_id_) {
            // Not for us, drain the data part
            zmq::message_t discard;
            (void)sub_socket_.recv(discard, zmq::recv_flags::dontwait);
            return kResultOk;
        }

        // Receive data
        zmq::message_t data_msg;
        auto data_result = sub_socket_.recv(data_msg, zmq::recv_flags::dontwait);
        if (!data_result.has_value()) {
            std::cerr << "Got envelope but no data\n";
            return kResultBad;
        }

        // If it's a request, remember who to reply to
        if (envelope.flags == MSG_FLAG_REQUEST) {
            last_requester_ = envelope.sender_id;
        }

        // Pass to handler
        return handler_.OnMessage(this, envelope, data_msg.data(), data_msg.size());

    } catch (const zmq::error_t& e) {
        std::cerr << "Receive error: " << e.what() << "\n";
        return kResultBad;
    }
}
