#ifndef BUFFER_POOL_H
#define BUFFER_POOL_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct BufferNode {
    char *data;
    size_t capacity;
    struct BufferNode *next;
} BufferNode;

typedef struct {
    BufferNode *head;
    size_t pool_size;
    size_t buffer_size;
} BufferPool;

BufferPool* create_buffer_pool(size_t pool_size, size_t buffer_size);
char* acquire_buffer(BufferPool *pool);
void release_buffer(BufferPool *pool, char *buffer);
void destroy_buffer_pool(BufferPool *pool);

#endif