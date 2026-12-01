#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "buffer_pool.hpp"
#include "thread_pool.hpp"

#define PORT 9090
#define BUFFER_SIZE 1024
#define NUM_BLOCKS 4096

BufferPool g_buffer_pool(BUFFER_SIZE, NUM_BLOCKS);

void handle_client(int client_fd) {
    void* raw_buf = g_buffer_pool.allocate();
    if (!raw_buf) { close(client_fd); return; }

    char* buf = static_cast<char*>(raw_buf);
    ssize_t bytes_read = read(client_fd, buf, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buf[bytes_read] = '\0';
        write(client_fd, buf, bytes_read);
    }

    g_buffer_pool.deallocate(raw_buf);
    close(client_fd);
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address));
    listen(server_fd, 128);

    std::cout << "NetStream-C Server listening on port " << PORT << "...\n";
    ThreadPool pool(4);

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_fd >= 0) {
            pool.enqueue([client_fd]() { handle_client(client_fd); });
        }
    }
    close(server_fd);
    return 0;
}
