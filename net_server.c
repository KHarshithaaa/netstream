#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "buffer_pool.h"

#define PORT 8080
#define BUFFER_SIZE 1024

BufferPool *global_pool;
pthread_mutex_t pool_mutex = PTHREAD_MUTEX_INITIALIZER;

void* handle_client(void *client_socket_ptr) {
    int client_socket = *((int *)client_socket_ptr);
    free(client_socket_ptr);

    pthread_mutex_lock(&pool_mutex);
    char *buffer = acquire_buffer(global_pool);
    pthread_mutex_unlock(&pool_mutex);

    if (!buffer) {
        close(client_socket);
        return NULL;
    }

    ssize_t bytes_read = read(client_socket, buffer, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        printf("[SERVER] Received payload: %s\n", buffer);
        
        const char *ack = "NETSTREAM-C ACK: Packet processed successfully.\n";
        write(client_socket, ack, strlen(ack));
    }

    pthread_mutex_lock(&pool_mutex);
    release_buffer(global_pool, buffer);
    pthread_mutex_unlock(&pool_mutex);

    close(client_socket);
    return NULL;
}

int main() {
    int server_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    global_pool = create_buffer_pool(10, BUFFER_SIZE);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("[SERVER] NetStream-C Server started on port %d...\n", PORT);

    while (1) {
        int *client_socket = (int *)malloc(sizeof(int));
        if (!client_socket) continue;

        *client_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (*client_socket < 0) {
            free(client_socket);
            perror("Accept failed");
            continue;
        }

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void *)client_socket) != 0) {
            perror("Thread creation failed");
            close(*client_socket);
            free(client_socket);
        }
        pthread_detach(thread_id);
    }

    destroy_buffer_pool(global_pool);
    close(server_fd);
    return 0;
}