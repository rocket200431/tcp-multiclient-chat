# TCP Multi-Client Chat Application using Sockets and Threads

## 1. Overview

This project implements a multi-client chat system using TCP sockets in C. The server handles multiple clients concurrently using threads. Clients communicate through a centralized server using either broadcast or private messaging.

---

## 2. Features

- Supports multiple clients simultaneously using multithreading
- Each client is assigned a unique identifier (socket file descriptor)
- Clients can:
  - Send broadcast messages to all connected users
  - Send private messages using the format `@<client_id>` message
- Server logs:
  - Client connection and disconnection events
  - All messages exchanged (including private messages)
- Join and leave notifications are displayed on both server and clients
- When a new client joins, the server sends the list of already connected users to that client
- Server continues running even after all clients disconnect

---

## 3. System Design

### Server Responsibilities

- Accept incoming client connections
- Create a new thread for each client
- Maintain a list of active clients
- Assign and track client IDs (socket file descriptors)
- Handle:
  - Broadcast messages
  - Private messages
  - Client disconnection
- Send existing user list to newly connected clients
- Ensure thread safety using mutex locks

---

### Client Responsibilities

- Connect to the server using IP and port
- Send username immediately after connecting
- Allow user to:
  - Send broadcast messages
  - Send private messages
- Run a separate thread to receive messages from server
- Display all messages including join/leave notifications

---

## 4. Communication Protocol

### Step 1: Client Connection

- Client connects to server
- Client sends its username as the first message
- Server assigns an ID (socket FD)
- Server sends existing users to the new client

Server output:  
[username joined | id=FD]

---

### Step 2: Messaging

#### Broadcast Message

Client input:  
hello everyone

Server sends to all clients:  
username: hello everyone

---

#### Private Message

Client input:  
@5 hi

Meaning:
- Send message only to client with ID = 5

Server logs:  
(private) sender: hi

---

### Step 3: Client Disconnection

When a client exits:  
[username left | id=FD]

---

## 5. Threading Model

- Each client is handled by a separate thread
- Shared resources (client list) are protected using a mutex
- Ensures safe concurrent access

---

## 6. Compilation and Execution

### Compile
`
gcc server.c -o server -lpthread
`

`
gcc client.c -o client -lpthread
`

---

### Run

Start server:  
`
./server <port>
`

Example:  
`
./server 2000
`

Start clients (in separate terminals):  
`
./client <server_ip> <port>
`

Example:  
`
./client 127.0.0.1 2000
`

---

## 7. Example Output

### Server Console

Server started on port 2000  
[krishna joined | id=4]  
[madhava joined | id=5]  
[madhusudhana joined | id=6]

krishna: hello everyone  
(private) madhava: hi

[krishna left | id=4]

---

### Client Console

Connected to server (127.0.0.1:2000)  
Enter your name:  
madhava  

[krishna joined | id=4]  

Type messages:  
Normal message -> broadcast  
@<client_id> message -> private (example: @5 hi)  
Type 'exit' to quit

krishna: hello everyone  
(private) krishna: hi

---

## 8. Key Concepts Used

- TCP Socket Programming
- Client-Server Architecture
- Multithreading using pthread
- Synchronization using mutex
- String parsing and protocol design

---

## 9. Additional Functionalities

- Multithreaded server for handling multiple clients concurrently
- Unique client identification using socket file descriptor
- Private messaging using `@<client_id>`
- Broadcast messaging without specifying recipient
- Join/leave notifications shared across all clients
- Synchronization of user list for newly connected clients
- Continuous server operation even after all clients disconnect
- Thread-safe handling of shared resources using mutex
- Concurrent message sending and receiving in client using threads

---

## 10. Conclusion

This project demonstrates a complete implementation of a multi-client chat application using TCP sockets and multithreading. It highlights key concepts such as concurrency, synchronization, and network communication.

The system fulfills all requirements of a client-server chat system and includes additional features like private messaging and dynamic user synchronization, making it robust and extendable for real-world applications.