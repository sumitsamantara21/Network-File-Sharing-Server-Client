#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#define BUFFER_SIZE 1024
const std::string PASSWORD = "student123";

ssize_t send_all(int sock, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t sent = send(sock, buf + total, len - total, 0);
        if (sent <= 0) return sent;
        total += sent;
    }
    return total;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cout << "Usage: ./client <server_ip> <port>\n";
        return 1;
    }

    std::string server_ip = argv[1];
    int port = atoi(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, server_ip.c_str(), &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address\n";
        return 1;
    }

    if (connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        return 1;
    }

    // Send authentication password
    send_all(sock, PASSWORD.c_str(), PASSWORD.size());

    char buffer[BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer));
    recv(sock, buffer, sizeof(buffer), 0);
    std::string response(buffer);

    if (response.find("AUTH_OK") == std::string::npos) {
        std::cout << "Auth failed\n";
        close(sock);
        return 0;
    }

    std::cout << "Authenticated.\n";

    while (true) {
        std::cout << "> ";
        std::string command;
        std::getline(std::cin, command);

        if (command.empty()) continue;

        send_all(sock, command.c_str(), command.size());

        if (command == "QUIT") {
            std::cout << "Disconnected.\n";
            break;
        }

        memset(buffer, 0, sizeof(buffer));
        ssize_t n = recv(sock, buffer, sizeof(buffer), 0);
        if (n <= 0) break;

        if (command.rfind("GET ", 0) == 0) {
            std::string filename = command.substr(4);
            std::ofstream file(filename, std::ios::binary);
            file.write(buffer, n);
            file.close();
            std::cout << "Downloaded: " << filename << std::endl;
        } 
        else if (command.rfind("PUT ", 0) == 0) {
            std::string filename = command.substr(4);
            std::ifstream file(filename, std::ios::binary);
            if (!file) {
                std::cout << "File not found.\n";
                continue;
            }
            std::ostringstream ss;
            ss << file.rdbuf();
            std::string content = ss.str();
            send_all(sock, content.c_str(), content.size());
            std::cout << "Uploaded: " << filename << std::endl;
        } 
        else {
            std::cout << buffer << std::endl;
        }
    }

    close(sock);
    return 0;
}
