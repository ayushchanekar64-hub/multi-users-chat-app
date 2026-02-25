# Multi-Client Chat Application

A real-time chat system built with C++ using TCP socket programming that supports multiple simultaneous client connections with advanced features like private messaging and command system.

## Features

### Core Features
- **Multi-client Support**: Handle multiple concurrent client connections using multithreading
- **Real-time Messaging**: Instant message broadcasting to all connected clients
- **User Management**: Unique username assignment and active user tracking
- **Connection Handling**: Graceful join/leave notifications and disconnection management
- **Cross-platform**: Compatible with both Linux and Windows systems

### Advanced Features
- **Private Messaging**: Send direct messages to specific users using `/pm <username> <message>`
- **Command System**: Built-in commands for enhanced functionality
- **Timestamps**: Every message includes a timestamp
- **Chat History**: Server logs all messages to `chat_history.log`
- **User Listing**: View all active users with `/users` command
- **Help System**: Get available commands with `/help`

## System Architecture

### How It Works Internally

#### Server Component
1. **Socket Creation**: The server creates a TCP socket using `socket()` system call
2. **Binding**: Binds the socket to a specific IP address and port using `bind()`
3. **Listening**: Puts the socket in listening mode with `listen()` to accept incoming connections
4. **Accepting Connections**: Uses `accept()` to accept new client connections in a loop
5. **Multithreading**: Each client connection is handled in a separate thread using `std::thread`
6. **Message Broadcasting**: Messages are broadcast to all connected clients except the sender
7. **Synchronization**: Uses mutexes (`std::mutex`) to ensure thread-safe operations on shared data

#### Client Component
1. **Socket Creation**: Creates a TCP socket for communication
2. **Connection**: Connects to the server using `connect()` with specified IP and port
3. **Username Registration**: Sends username to server for unique identification
4. **Bidirectional Communication**: Uses separate threads for sending and receiving messages
5. **Command Processing**: Handles special commands starting with `/`

### Key Networking Concepts

- **TCP Sockets**: Reliable, connection-oriented communication protocol
- **Port 8080**: Default port for chat server communication
- **IPv4 Support**: Uses `AF_INET` for IPv4 addressing
- **Thread Safety**: Mutex locks prevent race conditions in multi-client environment
- **Buffer Management**: Fixed-size buffers for efficient message handling

## File Structure

```
multi-client-chat-app/
├── server.cpp          # Main server application
├── client.cpp          # Client application
├── README.md           # This file
└── chat_history.log    # Server chat log (created automatically)
```

## Compilation and Setup

### Prerequisites

- **C++ Compiler**: GCC (Linux) or MinGW/Visual Studio (Windows)
- **Threading Support**: C++11 or higher for `std::thread`
- **Network Libraries**: Winsock2 (Windows) or Berkeley Sockets (Linux)

### Compilation Commands

#### Linux/macOS
```bash
# Compile server
g++ server.cpp -o server -pthread -std=c++11

# Compile client
g++ client.cpp -o client -pthread -std=c++11
```

#### Windows (using MinGW)
```bash
# Compile server
g++ server.cpp -o server.exe -lws2_32 -std=c++11

# Compile client
g++ client.cpp -o client.exe -lws2_32 -std=c++11
```

#### Windows (using Visual Studio)
```bash
# Compile server
cl server.cpp /Fe:server.exe ws2_32.lib

# Compile client
cl client.cpp /Fe:client.exe ws2_32.lib
```

## Running the Application

### Step 1: Start the Server
```bash
# On Linux/macOS
./server

# On Windows
server.exe
```

The server will start and display:
```
Chat Server started on port 8080
Waiting for client connections...
```

### Step 2: Start Client Applications
Open multiple terminal windows and run:
```bash
# On Linux/macOS
./client

# On Windows
client.exe
```

Each client will prompt for:
- Server IP (default: 127.0.0.1 for localhost)
- Server port (default: 8080)
- Username (must be unique)

### Step 3: Start Chatting
Once connected, you can:
- Type regular messages to broadcast to all users
- Use commands for special functionality
- Exit with `/quit` or `exit`

## Available Commands

### Client Commands
- `/pm <username> <message>` - Send private message to specific user
- `/users` - List all currently active users
- `/help` - Show available commands
- `/quit` or `exit` - Disconnect from server

### Example Usage
```
> Hello everyone!
[Server][14:30:25] Welcome to the chat server, Alice!
[Alice][14:30:26] Hello everyone!

> /pm Bob Hey Bob, how are you?
[PM to Bob][14:30:45] Hey Bob, how are you?

> /users
[Server][14:30:50] Active users: Alice Bob Charlie

> /help
[Server][14:30:55] Available commands: /pm <username> <message>, /users, /help
```

## Message Format

All messages follow this format:
```
[Sender][HH:MM:SS] Message content
```

Special messages:
- Server messages: `[Server][HH:MM:SS] Message`
- Private messages: `[PM from/to Username][HH:MM:SS] Message`

## Error Handling

The application includes comprehensive error handling for:
- Socket creation failures
- Connection errors
- Username conflicts
- Network interruptions
- Client disconnections

## Security Considerations

- Username validation prevents duplicates
- Connection limits prevent resource exhaustion
- Thread-safe operations prevent data corruption
- Graceful error handling prevents crashes

## Troubleshooting

### Common Issues

1. **Port Already in Use**
   - Change port number in both server and client
   - Kill existing processes using the port

2. **Connection Refused**
   - Ensure server is running before starting clients
   - Check firewall settings
   - Verify correct IP address and port

3. **Username Already Taken**
   - Choose a different username
   - Server enforces unique usernames

4. **Compilation Errors**
   - Ensure C++11 or higher support
   - Link required libraries (`-pthread` on Linux, `-lws2_32` on Windows)

### Debug Mode
Server logs all activities to console and `chat_history.log` file for debugging.

## Performance Considerations

- Thread pool could be implemented for better scalability
- Message queuing system for high-load scenarios
- Connection timeouts for inactive clients
- Memory optimization for large user counts

## Future Enhancements

- GUI interface using Qt or similar framework
- Encryption for secure communication
- File sharing capabilities
- User authentication system
- Room/channel support
- Message history persistence per user

## Technical Specifications

- **Language**: C++11
- **Protocol**: TCP/IP
- **Default Port**: 8080
- **Threading**: Multi-threaded with mutex synchronization
- **Buffer Size**: 4096 bytes for message buffer
- **Max Connections**: System-dependent (typically ~1000 for most systems)

## License

This project is open-source and available for educational purposes. Feel free to modify and enhance according to your needs.
