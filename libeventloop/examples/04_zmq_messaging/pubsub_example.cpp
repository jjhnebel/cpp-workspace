#include <signal.h>
#include <unistd.h>

#include <iostream>
#include <thread>

#include "core/event_loop.h"
#include "messaging/simple_publisher.h"
#include "messaging/simple_subscriber.h"
#include "timers/simple_timer.h"

// Timer that publishes messages
class PublishingTimer : public SimpleTimer {
   public:
    PublishingTimer(EventLoop* loop, SimplePublisher* pub)
        : SimpleTimer(loop), publisher_(pub), count_(0) {}

    Result OnFd(const zmq::pollitem_t& item) override {
        // Do normal timer stuff
        Result res = SimpleTimer::OnFd(item);

        // Publish a message
        if (publisher_) {
            count_++;
            std::string msg = "Message #" + std::to_string(count_);
            publisher_->Publish("timer", msg);
            publisher_->Publish("status", "Timer tick " + std::to_string(count_));
        }

        return res;
    }

   private:
    SimplePublisher* publisher_;
    int count_;
};

int main() {
    std::cout << "ZMQ Pub/Sub Example\n";
    std::cout << "Publisher sends on timer, subscriber receives async\n\n";

    zmq::context_t ctx;
    EventLoop loop;

    // Create publisher (not an event source, just sends)
    SimplePublisher publisher;
    publisher.Init(ctx, "tcp://127.0.0.1:5555");

    // Create subscriber (IS an event source)
    SimpleSubscriber subscriber;
    subscriber.Init(ctx, "tcp://127.0.0.1:5555");
    subscriber.Subscribe("timer");   // Subscribe to timer messages
    subscriber.Subscribe("status");  // And status messages

    // Publishing timer
    PublishingTimer timer(&loop, &publisher);
    timer.Init(2000, 10);  // Every 2 seconds, 10 times

    // Add event sources to loop
    loop.AddEventSource(subscriber);  // Subscriber is an event source
    loop.AddEventSource(timer);       // Timer too
    // Publisher is NOT added - it only sends

    std::cout << "Starting event loop...\n\n";
    loop.Run();

    std::cout << "\nEvent loop complete\n";
    return 0;
}
