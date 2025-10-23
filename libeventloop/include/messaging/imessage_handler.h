#ifndef EVENTLOOP_STUDY_INCLUDE_MESSAGING_IMESSAGE_HANDLER_H_
#define EVENTLOOP_STUDY_INCLUDE_MESSAGING_IMESSAGE_HANDLER_H_

#include "core/result.h"
#include "messaging/message_types.h"

class IEventSource;

class IMessageHandler {
   public:
    virtual ~IMessageHandler() = default;

    // Called when a message arrives
    virtual Result OnMessage(IEventSource* source, const MessageEnvelope& envelope,
                             const void* data, size_t size) = 0;
};

#endif
