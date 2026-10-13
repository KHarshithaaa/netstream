#include "buffer_pool.h"

BufferPool* create_buffer_pool(size_t pool_size, size_t buffer_size) {
    BufferPool *pool = (BufferPool *)malloc(sizeof(BufferPool));
    if (!pool) return NULL;

    pool->pool_size = pool_size;
    pool->buffer_size = buffer_size;
    pool->head = NULL;

    for (size_t i = 0; i < pool_size; i++) {
        BufferNode *node = (BufferNode *)malloc(sizeof(BufferNode));
        if (!node) continue;
        
        node->data = (char *)malloc(buffer_size);
        if (!node->data) {
            free(node);
            continue;
        }
        node->capacity = buffer_size;
        node->next = pool->head;
        pool->head = node;
    }
    return pool;
}

char* acquire_buffer(BufferPool *pool) {
    if (!pool || !pool->head) return NULL;
    BufferNode *node = pool->head;
    pool->head = node->next;
    return node->data;
}

void release_buffer(BufferPool *pool, char *buffer) {
    if (!pool || !buffer) return;
    BufferNode *node = (BufferNode *)malloc(sizeof(BufferNode));
    if (!node) return;
    
    node->data = buffer;
    node->capacity = pool->buffer_size;
    node->next = pool->head;
    pool->head = node;
}

void destroy_buffer_pool(BufferPool *pool) {
    if (!pool) return;
    BufferNode *current = pool->head;
    while (current) {
        BufferNode *next = current->next;
        free(current->data);
        free(current);
        current = next;
    }
    free(pool);
}