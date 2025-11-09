#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

#define BUFFER_SIZE 1024
const std::string PASSWORD = "student123";
const std::string SHARED_DIR = "shared";

ssize_t send_all(int sock, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t sent = send(sock, buf + total, len - total, 0);
        if (sent <= 0) return sent;
        total += sent;
    }
    return total;
}

void handle_client(int client_sock) {
    char buf[BUFFER_SIZE];
    memset(buf, 0, sizeof(buf));

    // Receive password
    ssize_t bytes = recv(client_sock, buf, sizeof(buf), 0);
    if (bytes <= 0) {
        close(client_sock);
        return;
    }

    std::string pass(buf);
    pass.erase(std::remove(pass.begin(), pass.end(), '\r'), pass.end());
    pass.erase(std::remove(pass.begin(), pass.end(), '\n'), pass.end());

    std::cout << "Client connected, received password: [" << pass << "]" << std::endl;

    if (pass != PASSWORD) {
        std::string resp = "AUTH_FAIL\n";
        send_all(client_sock, resp.c_str(), resp.size());
        close(client_sock);
        std::cout << "Auth failed for client." << std::endl;
        return;
    }

    send_all(client_sock, "AUTH_OK\n", 8);
    std::cout << "Client authenticated successfully." << std::endl;

    while (true) {
        memset(buf, 0, sizeof(buf));
        ssize_t n = recv(client_sock, buf, sizeof(buf), 0);
        if (n <= 0) break;

        std::string cmd(buf);
        cmd.erase(std::remove(cmd.begin(), cmd.end(), '\r'), cmd.end());
        cmd.erase(std::remove(cmd.begin(), cmd.end(), '\n'), cmd.end());

        if (cmd == "LIST") {
            system(("ls " + SHARED_DIR + " > temp.txt").c_str());
            std::ifstream fin("temp.txt");
            std::ostringstream oss;
            oss << fin.rdbuf();
            fin.close();
            std::string data = oss.str();
            send_all(client_sock, data.c_str(), data.size());
        } 
        else if (cmd.rfind("GET ", 0) == 0) {
            std::string filename = cmd.substr(4);
            std::ifstream file(SHARED_DIR + "/" + filename, std::ios::binary);
            if (!file) {
                std::string msg = "File not found\n";
                send_all(client_sock, msg.c_str(), msg.size());
                continue;
            }
            std::ostringstream ss;
            ss << file.rdbuf();
            std::string content = ss.str();
            send_all(client_sock, content.c_str(), content.size());
            std::cout << "File sent: " << filename << std::endl;
        } 
        else if (cmd.rfind("PUT ", 0) == 0) {
            std::string filename = cmd.substr(4);
            std::ofstream file(SHARED_DIR + "/" + filename, std::ios::binary);
            if (!file) continue;
            recv(client_sock, buf, sizeof(buf), 0);
            file.write(buf, strlen(buf));
            file.close();
            std::cout << "File received: " << filename << std::endl;
        } 
        else if (cmd == "QUIT") {
            std::cout << "Client disconnected." << std::endl;
            break;
        }
    }

    close(client_sock);
}

int main(int argc, char* argv[]) {
    int port = 9000;
    mkdir(SHARED_DIR.c_str(), 0755);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(sock, 5) < 0) { perror("listen"); return 1; }

    std::cout << "Server running on port " << port << std::endl << std::flush;

    while (true) {
        int client_sock = accept(sock, nullptr, nullptr);
        if (client_sock < 0) { perror("accept"); continue; }
        handle_client(client_sock);
    }

    close(sock);
    return 0;
}
