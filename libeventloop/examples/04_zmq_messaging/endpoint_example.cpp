#include <signal.h>
#include <unistd.h>

#include <chrono>
#include <iostream>
#include <thread>

#include "core/event_loop.h"
#include "messaging/endpoint.h"
#include "messaging/imessage_handler.h"
#include "timers/simple_timer.h"

// Message IDs for our test
enum MessageIds {
    MSG_PING = 1,
    MSG_PING_REPLY = 0x80000001,  // High bit for replies
    MSG_STATUS = 2,
    MSG_BROADCAST = 3
};

// Service IDs
enum ServiceIds { SERVICE_A = 100, SERVICE_B = 200, SERVICE_C = 300 };

// Message handler for Service A
class ServiceAHandler : public IMessageHandler {
   public:
    Result OnMessage(IEventSource* source, const MessageEnvelope& envelope, const void* data,
                     size_t size) override {
        std::string msg(static_cast<const char*>(data), size);

        std::cout << "[Service A] Received msg " << envelope.msg_id << " from "
                  << envelope.sender_id << ": " << msg << "\n";

        // If it's a ping request, send reply
        if (envelope.msg_id == MSG_PING && envelope.flags == MSG_FLAG_REQUEST) {
            std::string reply = "PONG from A";
            auto* endpoint = static_cast<Endpoint*>(source);
            endpoint->Send(MSG_PING_REPLY, reply.c_str(), reply.size(), envelope.sender_id);
        }

        return kResultOk;
    }
};

// Message handler for Service B
class ServiceBHandler : public IMessageHandler {
   public:
    Result OnMessage(IEventSource* /* source */, const MessageEnvelope& envelope, const void* data,
                     size_t size) override {
        std::string msg(static_cast<const char*>(data), size);

        std::cout << "[Service B] Received msg " << envelope.msg_id << " from "
                  << envelope.sender_id << ": " << msg << "\n";

        return kResultOk;
    }
};

// Timer that sends messages
class MessagingTimer : public SimpleTimer {
   public:
    MessagingTimer(EventLoop* loop, Endpoint* endpoint)
        : SimpleTimer(loop), endpoint_(endpoint), count_(0) {}

    Result OnFd(const zmq::pollitem_t& item) override {
        Result res = SimpleTimer::OnFd(item);

        count_++;

        if (count_ % 3 == 1) {
            // Send broadcast
            std::string msg = "Broadcast " + std::to_string(count_);
            std::cout << "\n[Timer] Broadcasting: " << msg << "\n";
            endpoint_->Send(MSG_BROADCAST, msg.c_str(), msg.size(), 0);
        } else if (count_ % 3 == 2) {
            // Send targeted message
            std::string msg = "Status update " + std::to_string(count_);
            std::cout << "\n[Timer] Sending to Service A: " << msg << "\n";
            endpoint_->Send(MSG_STATUS, msg.c_str(), msg.size(), SERVICE_A);
        } else {
            // Send request (expects reply)
            std::string msg = "Ping " + std::to_string(count_);
            std::cout << "\n[Timer] Sending request to Service A: " << msg << "\n";
            endpoint_->SendRequest(MSG_PING, msg.c_str(), msg.size(), SERVICE_A);
        }

        return res;
    }

   private:
    Endpoint* endpoint_;
    int count_;
};

int main() {
    std::cout << "Endpoint Example - Multiple Services\n";
    std::cout << "=====================================\n\n";

    zmq::context_t ctx;

    std::thread broker([&ctx]() {
        zmq::socket_t xsub(ctx, zmq::socket_type::xsub);
        zmq::socket_t xpub(ctx, zmq::socket_type::xpub);
        xsub.bind("tcp://127.0.0.1:5556");  // Publishers connect here
        xpub.bind("tcp://127.0.0.1:5555");  // Subscribers connect here

        zmq::proxy(xsub, xpub);  // Forward messages between them, blocks forever
    });
    broker.detach();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EventLoop loop;

    // Service A
    ServiceAHandler handler_a;
    Endpoint endpoint_a(SERVICE_A, handler_a);
    endpoint_a.Init(ctx);  // Use default addresses that match broker
    endpoint_a.Subscribe(MSG_PING);
    endpoint_a.Subscribe(MSG_STATUS);
    endpoint_a.Subscribe(MSG_BROADCAST);

    // Service B
    ServiceBHandler handler_b;
    Endpoint endpoint_b(SERVICE_B, handler_b);
    endpoint_b.Init(ctx);
    endpoint_b.Subscribe(MSG_BROADCAST);
    endpoint_b.Subscribe(MSG_PING_REPLY);

    // Timer that sends from Service B
    MessagingTimer timer(&loop, &endpoint_b);
    timer.Init(2000, 6);

    // Add to event loop
    loop.AddEventSource(endpoint_a);
    loop.AddEventSource(endpoint_b);
    loop.AddEventSource(timer);

    std::cout << "Starting event loop...\n";
    std::cout << "Service A (100) and Service B (200) running\n\n";

    loop.Run();

    std::cout << "\nEvent loop complete\n";
    return 0;
}
