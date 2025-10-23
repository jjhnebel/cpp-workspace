#ifndef EVENTLOOP_STUDY_INCLUDE_MESSAGING_MESSAGE_TYPES_H_
#define EVENTLOOP_STUDY_INCLUDE_MESSAGING_MESSAGE_TYPES_H_

#include <cstdint>

// Simplified message envelope (original has more fields)
struct MessageEnvelope {
    uint32_t msg_id;     // Message type ID
    uint32_t sender_id;  // Who sent it
    uint32_t target_id;  // Who should receive it
    uint32_t flags;      // Request/Reply/Normal
};

enum MessageFlags { MSG_FLAG_NORMAL = 0, MSG_FLAG_REQUEST = 1, MSG_FLAG_REPLY = 2 };

#endif
