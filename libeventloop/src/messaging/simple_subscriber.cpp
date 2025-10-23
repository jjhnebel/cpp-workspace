#include "messaging/simple_subscriber.h"

#include <iostream>

SimpleSubscriber::SimpleSubscriber() = default;

SimpleSubscriber::~SimpleSubscriber() {
    if (socket_.handle() != nullptr) {
        socket_.close();
    }
}

Result SimpleSubscriber::Init(zmq::context_t& ctx, const std::string& address) {
    try {
        socket_ = zmq::socket_t(ctx, zmq::socket_type::sub);
        socket_.connect(address);
        std::cout << "Subscriber connected to " << address << "\n";
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Subscriber init failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result SimpleSubscriber::Subscribe(const std::string& topic) {
    try {
        // Old API uses setsockopt
        socket_.setsockopt(ZMQ_SUBSCRIBE, topic.c_str(), topic.size());
        std::cout << "Subscribed to topic: '" << topic << "'\n";
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Subscribe failed: " << e.what() << "\n";
        return kResultBad;
    }
}

std::vector<zmq::pollitem_t> SimpleSubscriber::GetFds() {
    // ZMQ sockets use the socket pointer, not an fd
    return {{static_cast<void*>(socket_), 0, ZMQ_POLLIN, 0}};
}

Result SimpleSubscriber::OnFd(const zmq::pollitem_t& item) {
    if (item.socket != static_cast<void*>(socket_)) {
        return kResultBad;
    }

    try {
        // Receive topic
        zmq::message_t topic_msg;
        auto result = socket_.recv(topic_msg, zmq::recv_flags::dontwait);
        if (!result) {
            return kResultOk;  // No message yet
        }

        // Receive message
        zmq::message_t content_msg;
        result = socket_.recv(content_msg, zmq::recv_flags::dontwait);
        if (!result) {
            return kResultBad;  // Got topic but no message?
        }

        std::string topic(static_cast<char*>(topic_msg.data()), topic_msg.size());
        std::string content(static_cast<char*>(content_msg.data()), content_msg.size());

        std::cout << "[Subscriber] Received on '" << topic << "': " << content << "\n";

    } catch (const zmq::error_t& e) {
        std::cerr << "Receive error: " << e.what() << "\n";
        return kResultBad;
    }

    return kResultOk;
}
