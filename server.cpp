#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

using namespace std;

mutex clients_mutex;
mutex log_mutex;

struct Client {
    SOCKET socket;
    string username;
    string ip_address;
    bool is_active;
};

vector<Client> clients;
map<string, SOCKET> username_to_socket;

void log_message(const string& message) {
    lock_guard<mutex> lock(log_mutex);
    time_t now = time(nullptr);
    char* dt = ctime(&now);
    dt[strlen(dt) - 1] = '\0'; // Remove newline
    
    string log_entry = "[" + string(dt) + "] " + message;
    cout << log_entry << endl;
    
    // Also log to file
    ofstream log_file("chat_history.log", ios::app);
    if (log_file.is_open()) {
        log_file << log_entry << endl;
        log_file.close();
    }
}

string get_timestamp() {
    time_t now = time(nullptr);
    tm* timeinfo = localtime(&now);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", timeinfo);
    return string(buffer);
}

void broadcast_message(const string& message, SOCKET sender_socket = INVALID_SOCKET) {
    lock_guard<mutex> lock(clients_mutex);
    
    for (const auto& client : clients) {
        if (client.is_active && client.socket != sender_socket) {
            send(client.socket, message.c_str(), message.length(), 0);
        }
    }
}

void send_to_client(SOCKET client_socket, const string& message) {
    send(client_socket, message.c_str(), message.length(), 0);
}

void handle_private_message(const string& sender, const string& target_user, const string& message) {
    lock_guard<mutex> lock(clients_mutex);
    
    auto it = username_to_socket.find(target_user);
    if (it != username_to_socket.end()) {
        string private_msg = "[PM from " + sender + "][" + get_timestamp() + "] " + message;
        send_to_client(it->second, private_msg);
        
        // Also send confirmation to sender
        string confirmation = "[PM to " + target_user + "][" + get_timestamp() + "] " + message;
        auto sender_it = username_to_socket.find(sender);
        if (sender_it != username_to_socket.end()) {
            send_to_client(sender_it->second, confirmation);
        }
        
        log_message("Private message: " + sender + " -> " + target_user + ": " + message);
    } else {
        // User not found, notify sender
        auto sender_it = username_to_socket.find(sender);
        if (sender_it != username_to_socket.end()) {
            string error_msg = "[Server][" + get_timestamp() + "] User '" + target_user + "' not found.";
            send_to_client(sender_it->second, error_msg);
        }
    }
}

void list_users(SOCKET client_socket) {
    lock_guard<mutex> lock(clients_mutex);
    
    string user_list = "[Server][" + get_timestamp() + "] Active users: ";
    for (const auto& client : clients) {
        if (client.is_active) {
            user_list += client.username + " ";
        }
    }
    
    send_to_client(client_socket, user_list);
}

void handle_commands(const string& message, const string& sender) {
    if (message.substr(0, 7) == "/pm ") {
        // Private message format: /pm username message
        istringstream iss(message.substr(4));
        string target_user, pm_message;
        if (iss >> target_user) {
            getline(iss >> ws, pm_message);
            if (!pm_message.empty()) {
                handle_private_message(sender, target_user, pm_message);
            }
        }
    } else if (message == "/users") {
        auto sender_it = username_to_socket.find(sender);
        if (sender_it != username_to_socket.end()) {
            list_users(sender_it->second);
        }
    } else if (message == "/help") {
        auto sender_it = username_to_socket.find(sender);
        if (sender_it != username_to_socket.end()) {
            string help_msg = "[Server][" + get_timestamp() + "] Available commands: /pm <username> <message>, /users, /help";
            send_to_client(sender_it->second, help_msg);
        }
    }
}

void handle_client(Client client) {
    char buffer[4096];
    string welcome_message = "[Server][" + get_timestamp() + "] Welcome to the chat server, " + client.username + "!";
    send_to_client(client.socket, welcome_message);
    
    string join_message = "[Server][" + get_timestamp() + "] " + client.username + " has joined the chat.";
    broadcast_message(join_message, client.socket);
    log_message(client.username + " connected from " + client.ip_address);
    
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client.socket, buffer, sizeof(buffer), 0);
        
        if (bytes_received <= 0) {
            // Client disconnected
            break;
        }
        
        string message(buffer);
        message.erase(message.find_last_not_of("\r\n") + 1); // Remove trailing newlines
        
        if (message.empty()) continue;
        
        // Check if it's a command
        if (message[0] == '/') {
            handle_commands(message, client.username);
        } else {
            // Regular chat message
            string formatted_message = "[" + client.username + "][" + get_timestamp() + "] " + message;
            broadcast_message(formatted_message, client.socket);
            log_message(client.username + ": " + message);
        }
    }
    
    // Client disconnected
    {
        lock_guard<mutex> lock(clients_mutex);
        for (auto& c : clients) {
            if (c.socket == client.socket) {
                c.is_active = false;
                break;
            }
        }
        username_to_socket.erase(client.username);
    }
    
    string leave_message = "[Server][" + get_timestamp() + "] " + client.username + " has left the chat.";
    broadcast_message(leave_message);
    log_message(client.username + " disconnected");
    
    closesocket(client.socket);
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Failed to initialize Winsock" << endl;
        return 1;
    }
#endif

    const int PORT = 8080;
    SOCKET server_socket;
    struct sockaddr_in server_addr, client_addr;
    
    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        cerr << "Failed to create socket" << endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Set socket options to allow address reuse
    int opt = 1;
#ifdef _WIN32
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
#else
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
    
    // Prepare server address structure
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Failed to bind socket" << endl;
        closesocket(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Listen for connections
    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "Failed to listen" << endl;
        closesocket(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    cout << "Chat Server started on port " << PORT << endl;
    cout << "Waiting for client connections..." << endl;
    log_message("Server started on port " + to_string(PORT));
    
    while (true) {
        socklen_t client_addr_size = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_addr_size);
        
        if (client_socket == INVALID_SOCKET) {
            cerr << "Failed to accept client connection" << endl;
            continue;
        }
        
        // Get client IP address
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        
        // Receive username from client
        char username_buffer[256];
        memset(username_buffer, 0, sizeof(username_buffer));
        int bytes_received = recv(client_socket, username_buffer, sizeof(username_buffer), 0);
        
        if (bytes_received <= 0) {
            closesocket(client_socket);
            continue;
        }
        
        string username(username_buffer);
        username.erase(username.find_last_not_of("\r\n") + 1); // Remove trailing newlines
        
        // Check if username is already taken
        bool username_taken = false;
        {
            lock_guard<mutex> lock(clients_mutex);
            for (const auto& client : clients) {
                if (client.is_active && client.username == username) {
                    username_taken = true;
                    break;
                }
            }
        }
        
        if (username_taken) {
            string error_msg = "Username already taken. Please try again.";
            send(client_socket, error_msg.c_str(), error_msg.length(), 0);
            closesocket(client_socket);
            continue;
        }
        
        // Add client to list
        Client new_client;
        new_client.socket = client_socket;
        new_client.username = username;
        new_client.ip_address = string(client_ip);
        new_client.is_active = true;
        
        {
            lock_guard<mutex> lock(clients_mutex);
            clients.push_back(new_client);
            username_to_socket[username] = client_socket;
        }
        
        // Create thread to handle client
        thread client_thread(handle_client, new_client);
        client_thread.detach();
    }
    
    closesocket(server_socket);
#ifdef _WIN32
    WSACleanup();
#endif
    
    return 0;
}
