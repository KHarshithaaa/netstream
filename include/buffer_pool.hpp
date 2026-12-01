#pragma once
#include <cstddef>
#include <cstdint>
#include <mutex>

class BufferPool {
private:
    struct Node { Node* next; };
    size_t block_size_;
    size_t pool_size_;
    void* memory_block_;
    Node* free_list_;
    std::mutex mutex_;

public:
    BufferPool(size_t block_size, size_t num_blocks)
        : block_size_(block_size < sizeof(Node) ? sizeof(Node) : block_size),
          pool_size_(num_blocks), free_list_(nullptr) {
        memory_block_ = ::operator new(block_size_ * pool_size_);
        char* ptr = static_cast<char*>(memory_block_);
        for (size_t i = 0; i < pool_size_; ++i) {
            Node* node = reinterpret_cast<Node*>(ptr + (i * block_size_));
            node->next = free_list_;
            free_list_ = node;
        }
    }

    ~BufferPool() { ::operator delete(memory_block_); }

    void* allocate() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!free_list_) return nullptr;
        Node* node = free_list_;
        free_list_ = free_list_->next;
        return static_cast<void*>(node);
    }

    void deallocate(void* ptr) {
        if (!ptr) return;
        std::lock_guard<std::mutex> lock(mutex_);
        Node* node = static_cast<Node*>(ptr);
        node->next = free_list_;
        free_list_ = node;
    }
};
