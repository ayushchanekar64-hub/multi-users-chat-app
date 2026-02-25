#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <cstring>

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

mutex cout_mutex;

void clear_input_buffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void safe_print(const string& message) {
    lock_guard<mutex> lock(cout_mutex);
    cout << "\r" << string(50, ' ') << "\r"; // Clear current line
    cout << message << endl;
    cout << "> "; // Show prompt again
    cout.flush();
}

void receive_messages(SOCKET client_socket) {
    char buffer[4096];
    
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
        
        if (bytes_received <= 0) {
            safe_print("[Connection lost] Server disconnected.");
            break;
        }
        
        string message(buffer);
        safe_print(message);
    }
    
#ifdef _WIN32
    WSACleanup();
#endif
    exit(0);
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Failed to initialize Winsock" << endl;
        return 1;
    }
#endif

    string server_ip;
    int server_port;
    string username;
    
    cout << "=== Multi-Client Chat Application ===" << endl;
    cout << "Enter server IP (default: 127.0.0.1): ";
    getline(cin, server_ip);
    
    if (server_ip.empty()) {
        server_ip = "127.0.0.1";
    }
    
    cout << "Enter server port (default: 8080): ";
    string port_str;
    getline(cin, port_str);
    
    if (port_str.empty()) {
        server_port = 8080;
    } else {
        server_port = stoi(port_str);
    }
    
    cout << "Enter your username: ";
    getline(cin, username);
    
    if (username.empty()) {
        cerr << "Username cannot be empty!" << endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Create socket
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == INVALID_SOCKET) {
        cerr << "Failed to create socket" << endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Prepare server address structure
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    
    if (inet_pton(AF_INET, server_ip.c_str(), &server_addr.sin_addr) <= 0) {
        cerr << "Invalid server IP address" << endl;
        closesocket(client_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Connect to server
    if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Failed to connect to server" << endl;
        closesocket(client_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    cout << "Connecting to server..." << endl;
    
    // Send username to server
    if (send(client_socket, username.c_str(), username.length(), 0) == SOCKET_ERROR) {
        cerr << "Failed to send username" << endl;
        closesocket(client_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    // Receive welcome message or error
    char welcome_buffer[256];
    memset(welcome_buffer, 0, sizeof(welcome_buffer));
    int bytes_received = recv(client_socket, welcome_buffer, sizeof(welcome_buffer), 0);
    
    if (bytes_received <= 0) {
        cerr << "Failed to receive server response" << endl;
        closesocket(client_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    string welcome_message(welcome_buffer);
    if (welcome_message.find("Username already taken") != string::npos) {
        cerr << welcome_message << endl;
        closesocket(client_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    
    cout << welcome_message << endl;
    cout << "Connected to chat server!" << endl;
    cout << "Type '/help' for available commands." << endl;
    cout << "Type '/quit' or 'exit' to leave the chat." << endl;
    cout << "----------------------------------------" << endl;
    
    // Start thread to receive messages
    thread receiver_thread(receive_messages, client_socket);
    receiver_thread.detach();
    
    // Main loop for sending messages
    string message;
    while (true) {
        cout << "> ";
        cout.flush();
        
        getline(cin, message);
        
        if (message.empty()) continue;
        
        // Check for quit commands
        if (message == "/quit" || message == "exit") {
            break;
        }
        
        // Send message to server
        if (send(client_socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
            cerr << "Failed to send message" << endl;
            break;
        }
    }
    
    cout << "Disconnecting from server..." << endl;
    closesocket(client_socket);
    
#ifdef _WIN32
    WSACleanup();
#endif
    
    return 0;
}
