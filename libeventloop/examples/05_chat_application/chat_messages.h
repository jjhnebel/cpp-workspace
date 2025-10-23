#ifndef CHAT_MESSAGES_H_
#define CHAT_MESSAGES_H_

enum ChatMessageType {
    // Client -> Server
    MSG_JOIN = 100,        // Join chat with username
    MSG_LEAVE = 101,       // Leave chat
    MSG_CHAT = 102,        // Send chat message
    MSG_LIST_USERS = 103,  // Request user list

    // Server -> Client
    MSG_CHAT_BROADCAST = 200,  // Chat message to all
    MSG_USER_JOINED = 201,     // Notify user joined
    MSG_USER_LEFT = 202,       // Notify user left
    MSG_USER_LIST = 203,       // Current user list
    MSG_ERROR = 204            // Error message
};

// Message payloads (simple text protocol for now)
// FORMAT: "username:message" for chat
// FORMAT: "username" for join/leave
// FORMAT: "user1,user2,user3" for user list

#endif