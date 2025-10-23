# Distributed Chat Application

Demonstrates the event loop framework with a real multi-user chat system.

## Running
1. Start server: `./chat_server`
2. Start multiple clients: `./chat_client` (in separate terminals)
3. Join with `/join <username>`
4. Chat freely!

## Architecture
- Server maintains user sessions and routes messages
- Clients handle user input and display
- All communication through ZMQ pub/sub via central broker
- Non-blocking I/O with event loop integration
