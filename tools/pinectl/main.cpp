#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <cstring>

#include <sys/socket.h>
#include <sys/un.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PINE_PORT 28012

void send_v2_command(int sock, uint8_t cmd, const std::vector<uint8_t>& payload, std::vector<uint8_t>& out_reply) {
    uint32_t req_size = 2 + payload.size();
    uint32_t total_size = 4 + req_size;
    std::vector<uint8_t> req(total_size);
    memcpy(req.data(), &req_size, sizeof(req_size));
    req[4] = 0x10; // MsgV2
    req[5] = cmd;
    if (!payload.empty()) {
        memcpy(req.data() + 6, payload.data(), payload.size());
    }
    send(sock, req.data(), req.size(), 0);

    uint32_t reply_size;
    if (recv(sock, &reply_size, sizeof(reply_size), 0) <= 0) return;

    out_reply.resize(reply_size - 4);
    recv(sock, out_reply.data(), out_reply.size(), 0);
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "Socket creation failed" << std::endl;
        return 1;
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PINE_PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address" << std::endl;
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cerr << "Connection Failed" << std::endl;
        return 1;
    }

    std::vector<uint8_t> reply;

    // MsgTitle (0xB)
    uint32_t req_size = 1;
    uint32_t total_size = 4 + req_size;
    std::vector<uint8_t> req(total_size);
    memcpy(req.data(), &req_size, sizeof(req_size));
    req[4] = 0xB; // MsgTitle
    send(sock, req.data(), req.size(), 0);

    uint32_t title_reply_size;
    if (recv(sock, &title_reply_size, sizeof(title_reply_size), 0) > 0) {
        std::vector<uint8_t> title_reply(title_reply_size - 4);
        recv(sock, title_reply.data(), title_reply.size(), 0);
        if (title_reply[0] == 0) {
            std::string title(reinterpret_cast<char*>(&title_reply[5]));
            std::cout << "Current Title: " << title << std::endl;
        }
    }

    std::cout << "Negotiating V2 Protocol..." << std::endl;
    send_v2_command(sock, 1, {}, reply);
    if (reply.size() >= 4 && reply[0] == 0) {
        uint16_t version = (reply[0] << 8) | reply[1];
        std::cout << "V2 Version: " << version << std::endl;
    } else {
        std::cerr << "Negotiation failed." << std::endl;
    }

    std::cout << "Toggling Pause..." << std::endl;
    send_v2_command(sock, 2, {}, reply);

    std::cout << "Subscribing to syscall trace..." << std::endl;
    send_v2_command(sock, 3, {4}, reply); // 4 = dummy syscall event

    std::cout << "Polling events for 5 seconds..." << std::endl;
    for (int i = 0; i < 5; ++i) {
        send_v2_command(sock, 4, {}, reply);
        if (reply.size() >= 3 && reply[0] == 0) {
            uint16_t ev_len = (reply[1] << 8) | reply[2];
            if (ev_len <= reply.size() - 3) {
                std::string ev_data(reinterpret_cast<char*>(&reply[3]), ev_len);
                std::cout << "Event received: " << ev_data << std::endl;
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    close(sock);
    return 0;
}
