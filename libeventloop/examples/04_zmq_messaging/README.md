# Endpoint Example - Message Routing with ZMQ

## Overview

This example demonstrates a simplified message routing system using ZeroMQ (ZMQ) pub/sub patterns integrated with an event loop. It shows how multiple services can communicate using message envelopes with routing metadata, filtered subscriptions, and request/reply patterns.

## Architecture

```
Service B (200) ──pub──> ┌─────────┐ <──sub── Service A (100)
                         │  BROKER │
Service A (100) ──pub──> └─────────┘ <──sub── Service B (200)
                         XSUB:5556 XPUB:5555
```

## Components

### Message Broker
- Runs in a separate thread using ZMQ's `proxy()` function
- XSUB socket on port 5556 receives from publishers
- XPUB socket on port 5555 sends to subscribers
- Forwards messages and subscription requests between services

### Service A (ID: 100)
- **Role**: Reactive responder
- **Subscribes to**: MSG_PING, MSG_STATUS, MSG_BROADCAST
- **Behavior**: Prints received messages, responds to ping requests with pong

### Service B (ID: 200)
- **Role**: Active sender with timer
- **Subscribes to**: MSG_BROADCAST, MSG_PING_REPLY
- **Behavior**: Sends different message types every 2 seconds

### Message Types
```cpp
MSG_PING = 1              // Request for pong
MSG_PING_REPLY = 0x80000001  // Pong response
MSG_STATUS = 2            // Targeted status update
MSG_BROADCAST = 3         // Broadcast to all
```

## Message Flow Patterns

### 1. Broadcast Messages
- Sent with `target_id = 0`
- All services subscribed to MSG_BROADCAST receive it
- Example: "Broadcast 1" sent by Service B, received by both A and B

### 2. Targeted Messages
- Sent with specific `target_id` (e.g., SERVICE_A = 100)
- Only the targeted service processes it (filtered in handler)
- Example: "Status update 2" sent to Service A only

### 3. Request/Reply Pattern
- Service B sends MSG_PING request to Service A
- Service A's handler detects request flag and sends MSG_PING_REPLY
- Reply is targeted back to original requester (Service B)

## Message Envelope Structure

Each message has a 16-byte envelope:
```cpp
struct MessageEnvelope {
    uint32_t msg_id;      // Message type (network byte order)
    uint32_t sender_id;   // Who sent it
    uint32_t target_id;   // Who should receive (0 = broadcast)
    uint32_t flags;       // MSG_FLAG_REQUEST, MSG_FLAG_REPLY, etc.
};
```

## Subscription Filtering

ZMQ filters messages based on binary prefix matching:
- Each subscription creates a filter on the first N bytes
- Message ID is first 4 bytes of envelope (network byte order)
- Only matching messages are delivered to the subscriber

## Timeline

```
Time  Action
0s    Services initialize, connect to broker
2s    Timer fires: Broadcast "Broadcast 1" → Both services receive
4s    Timer fires: Send "Status update 2" → Only Service A receives
6s    Timer fires: Send "Ping 3" request → Service A receives, sends pong → Service B receives reply
8s    Timer fires: Broadcast "Broadcast 4" → Both services receive
10s   Timer fires: Send "Status update 5" → Only Service A receives
12s   Timer fires: Send "Ping 6" request → Service A receives, sends pong → Service B receives reply
      Timer stops after 6 iterations
```

## Key Concepts Demonstrated

1. **Event Loop Integration**: ZMQ sockets as event sources alongside timers
2. **Message Routing**: Using envelopes with sender/target/message IDs
3. **Binary Filtering**: Subscription based on message ID prefix
4. **Request/Reply**: Asynchronous request with routed response
5. **Proxy Pattern**: Central broker eliminates N×N connections
6. **Non-blocking I/O**: All operations integrated with single-threaded event loop

## Building and Running

```bash
cd cmake-build-debug
make endpoint_example
./endpoint_example
```

Expected output shows:
- Service initialization and subscriptions
- Timer-driven message sending every 2 seconds
- Services receiving messages based on subscriptions and routing
- Request/reply exchanges between services