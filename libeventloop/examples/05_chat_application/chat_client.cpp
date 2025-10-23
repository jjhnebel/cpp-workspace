#include <unistd.h>

#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

#include "chat_messages.h"
#include "core/event_loop.h"
#include "core/ievent_source.h"
#include "messaging/endpoint.h"
#include "messaging/imessage_handler.h"

class ChatClient : public IMessageHandler, public IEventSource {
   public:
    ChatClient() : client_id_(GenerateClientId()), endpoint_(client_id_, *this), joined_(false) {}

    Result Init(zmq::context_t& ctx) {
        endpoint_.Init(ctx);

        // Subscribe to server->client messages
        endpoint_.Subscribe(MSG_CHAT_BROADCAST);
        endpoint_.Subscribe(MSG_USER_JOINED);
        endpoint_.Subscribe(MSG_USER_LEFT);
        endpoint_.Subscribe(MSG_USER_LIST);
        endpoint_.Subscribe(MSG_ERROR);

        std::cout << "Chat Client (ID: " << client_id_ << ")\n";
        std::cout << "Commands:\n";
        std::cout << "  /join <username>  - Join chat\n";
        std::cout << "  /list            - List users\n";
        std::cout << "  /quit            - Leave chat and exit\n";
        std::cout << "  <message>        - Send chat message\n\n";

        return kResultOk;
    }

    // IMessageHandler - handle messages from server
    Result OnMessage(IEventSource*, const MessageEnvelope& envelope, const void* data,
                     size_t size) override {
        std::string payload(static_cast<const char*>(data), size);

        switch (envelope.msg_id) {
            case MSG_CHAT_BROADCAST:
                HandleChatMessage(payload);
                break;
            case MSG_USER_JOINED:
                std::cout << "*** " << payload << " joined the chat ***\n";
                break;
            case MSG_USER_LEFT:
                std::cout << "*** " << payload << " left the chat ***\n";
                break;
            case MSG_USER_LIST:
                HandleUserList(payload);
                break;
            case MSG_ERROR:
                std::cout << "!!! Error: " << payload << " !!!\n";
                break;
        }

        return kResultOk;
    }

    // IEventSource - handle stdin input
    std::vector<zmq::pollitem_t> GetFds() override {
        return {{nullptr, STDIN_FILENO, ZMQ_POLLIN, 0}};
    }

    Result OnFd(const zmq::pollitem_t&) override {
        std::string line;
        if (!std::getline(std::cin, line)) {
            return kResultBad;  // EOF
        }

        if (line.empty()) {
            return kResultOk;
        }

        // Handle commands
        if (line[0] == '/') {
            return HandleCommand(line);
        }

        // Regular chat message
        if (!joined_) {
            std::cout << "!!! You must join first with /join <username> !!!\n";
            return kResultOk;
        }

        endpoint_.Send(MSG_CHAT, line.c_str(), line.size(), 1);  // Server ID = 1
        return kResultOk;
    }

    Endpoint& GetEndpoint() {
        return endpoint_;
    }
    EventLoop* GetLoop() {
        return loop_;
    }
    void SetLoop(EventLoop* loop) {
        loop_ = loop;
    }

   private:
    Result HandleCommand(const std::string& line) {
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "/join") {
            std::string username;
            iss >> username;
            if (username.empty()) {
                std::cout << "!!! Usage: /join <username> !!!\n";
                return kResultOk;
            }

            if (joined_) {
                std::cout << "!!! Already joined as " << username_ << " !!!\n";
                return kResultOk;
            }

            username_ = username;
            endpoint_.Send(MSG_JOIN, username.c_str(), username.size(), 1);
            joined_ = true;
            std::cout << "*** Joining as " << username << " ***\n";
        } else if (cmd == "/list") {
            if (!joined_) {
                std::cout << "!!! You must join first !!!\n";
                return kResultOk;
            }
            endpoint_.Send(MSG_LIST_USERS, "", 0, 1);
        } else if (cmd == "/quit") {
            if (joined_) {
                endpoint_.Send(MSG_LEAVE, username_.c_str(), username_.size(), 1);
            }
            std::cout << "*** Goodbye! ***\n";
            if (loop_) {
                loop_->Stop();
            }
        } else {
            std::cout << "!!! Unknown command: " << cmd << " !!!\n";
        }

        return kResultOk;
    }

    void HandleChatMessage(const std::string& payload) {
        // Format: "username:message"
        size_t colon = payload.find(':');
        if (colon == std::string::npos) {
            return;
        }

        std::string sender = payload.substr(0, colon);
        std::string message = payload.substr(colon + 1);

        std::cout << "[" << sender << "] " << message << "\n";
    }

    void HandleUserList(const std::string& payload) {
        std::cout << "*** Online users: " << payload << " ***\n";
    }

    static uint32_t GenerateClientId() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<uint32_t> dist(1000, 9999);
        return dist(gen);
    }

    uint32_t client_id_;
    Endpoint endpoint_;
    EventLoop* loop_ = nullptr;
    bool joined_;
    std::string username_;
};

int main() {
    std::cout << "Chat Client Starting...\n";
    std::cout << "======================\n\n";

    zmq::context_t ctx;

    // Client doesn't need its own broker - connects to server's
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EventLoop loop;
    ChatClient client;
    client.Init(ctx);
    client.SetLoop(&loop);

    // Add both endpoint and stdin reader
    loop.AddEventSource(client.GetEndpoint());
    loop.AddEventSource(client);  // Client itself is stdin reader

    loop.Run();

    return 0;
}
