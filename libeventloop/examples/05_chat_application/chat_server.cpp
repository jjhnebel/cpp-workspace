#include <iostream>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include "chat_messages.h"
#include "core/event_loop.h"
#include "messaging/endpoint.h"
#include "messaging/imessage_handler.h"

class ChatServer : public IMessageHandler {
   public:
    ChatServer() : endpoint_(1, *this) {}  // Server ID = 1

    Result Init(zmq::context_t& ctx) {
        endpoint_.Init(ctx);

        // Subscribe to all client->server messages
        endpoint_.Subscribe(MSG_JOIN);
        endpoint_.Subscribe(MSG_LEAVE);
        endpoint_.Subscribe(MSG_CHAT);
        endpoint_.Subscribe(MSG_LIST_USERS);

        std::cout << "Chat server started\n";
        return kResultOk;
    }

    Result OnMessage(IEventSource* /* source */, const MessageEnvelope& envelope, const void* data,
                     size_t size) override {
        std::string payload(static_cast<const char*>(data), size);

        switch (envelope.msg_id) {
            case MSG_JOIN:
                HandleJoin(envelope.sender_id, payload);
                break;
            case MSG_LEAVE:
                HandleLeave(envelope.sender_id);
                break;
            case MSG_CHAT:
                HandleChat(envelope.sender_id, payload);
                break;
            case MSG_LIST_USERS:
                SendUserList(envelope.sender_id);
                break;
            default:;
        }

        return kResultOk;
    }

    Endpoint& GetEndpoint() {
        return endpoint_;
    }

   private:
    void HandleJoin(uint32_t client_id, const std::string& username) {
        // Check if already joined
        if (users_.find(client_id) != users_.end()) {
            SendError(client_id, "Already joined");
            return;
        }

        // Add user
        users_[client_id] = username;
        std::cout << "[Server] User joined: " << username << " (ID: " << client_id << ")\n";

        // Broadcast to all users
        BroadcastMessage(MSG_USER_JOINED, username);

        // Send current user list to new user
        SendUserList(client_id);
    }

    void HandleLeave(uint32_t client_id) {
        auto it = users_.find(client_id);
        if (it == users_.end()) {
            return;  // Not joined
        }

        std::string username = it->second;
        users_.erase(it);

        std::cout << "[Server] User left: " << username << "\n";

        // Broadcast to remaining users
        BroadcastMessage(MSG_USER_LEFT, username);
    }

    void HandleChat(uint32_t client_id, const std::string& message) {
        auto it = users_.find(client_id);
        if (it == users_.end()) {
            SendError(client_id, "Not joined");
            return;
        }

        // Format: "username:message"
        std::string formatted = it->second + ":" + message;

        std::cout << "[Server] Chat: " << formatted << "\n";

        // Broadcast to all users
        BroadcastMessage(MSG_CHAT_BROADCAST, formatted);
    }

    void SendUserList(uint32_t client_id) {
        std::stringstream ss;
        bool first = true;
        for (const auto& [id, name] : users_) {
            if (!first) ss << ",";
            ss << name;
            first = false;
        }

        endpoint_.Send(MSG_USER_LIST, ss.str().c_str(), ss.str().size(), client_id);
    }

    void SendError(uint32_t client_id, const std::string& error) {
        endpoint_.Send(MSG_ERROR, error.c_str(), error.size(), client_id);
    }

    void BroadcastMessage(uint32_t msg_type, const std::string& content) {
        // Send to all connected users
        for (const auto& [client_id, username] : users_) {
            endpoint_.Send(msg_type, content.c_str(), content.size(), client_id);
        }
    }

    Endpoint endpoint_;
    std::unordered_map<uint32_t, std::string> users_;  // client_id -> username
};

int main() {
    std::cout << "Chat Server Starting...\n";
    std::cout << "======================\n\n";

    zmq::context_t ctx;

    // Start broker
    std::thread broker([&ctx]() {
        zmq::socket_t xsub(ctx, zmq::socket_type::xsub);
        zmq::socket_t xpub(ctx, zmq::socket_type::xpub);
        xsub.bind("tcp://127.0.0.1:5556");
        xpub.bind("tcp://127.0.0.1:5555");
        zmq::proxy(xsub, xpub);
    });
    broker.detach();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EventLoop loop;
    ChatServer server;
    server.Init(ctx);

    loop.AddEventSource(server.GetEndpoint());

    std::cout << "Server ready. Waiting for clients...\n\n";
    loop.Run();

    return 0;
}
