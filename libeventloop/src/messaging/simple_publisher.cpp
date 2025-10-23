#include "messaging/simple_publisher.h"

#include <chrono>
#include <iostream>
#include <thread>

SimplePublisher::SimplePublisher() = default;

SimplePublisher::~SimplePublisher() {
    if (socket_.handle() != nullptr) {
        socket_.close();
    }
}

Result SimplePublisher::Init(zmq::context_t& ctx, const std::string& address) {
    try {
        socket_ = zmq::socket_t(ctx, zmq::socket_type::pub);
        socket_.bind(address);

        // Publishers need time to establish connections
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        std::cout << "Publisher bound to " << address << "\n";
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Publisher init failed: " << e.what() << "\n";
        return kResultBad;
    }
}

Result SimplePublisher::Publish(const std::string& topic, const std::string& message) {
    try {
        // Send topic first
        socket_.send(zmq::buffer(topic), zmq::send_flags::sndmore);
        // Then message
        socket_.send(zmq::buffer(message), zmq::send_flags::none);
        return kResultOk;
    } catch (const zmq::error_t& e) {
        std::cerr << "Publish failed: " << e.what() << "\n";
        return kResultBad;
    }
}
