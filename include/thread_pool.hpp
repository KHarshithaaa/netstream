#pragma once
#include <pthread.h>
#include <queue>
#include <functional>
#include <vector>

class ThreadPool {
private:
    std::vector<pthread_t> workers_;
    std::queue<std::function<void()>> tasks_;
    pthread_mutex_t queue_lock_;
    pthread_cond_t cv_;
    bool stop_;

    static void* worker_routine(void* arg) {
        ThreadPool* pool = static_cast<ThreadPool*>(arg);
        while (true) {
            pthread_mutex_lock(&pool->queue_lock_);
            while (!pool->stop_ && pool->tasks_.empty()) {
                pthread_cond_wait(&pool->cv_, &pool->queue_lock_);
            }
            if (pool->stop_ && pool->tasks_.empty()) {
                pthread_mutex_unlock(&pool->queue_lock_);
                return nullptr;
            }
            auto task = std::move(pool->tasks_.front());
            pool->tasks_.pop();
            pthread_mutex_unlock(&pool->queue_lock_);
            task();
        }
    }

public:
    explicit ThreadPool(size_t threads) : stop_(false) {
        pthread_mutex_init(&queue_lock_, nullptr);
        pthread_cond_init(&cv_, nullptr);
        workers_.resize(threads);
        for (size_t i = 0; i < threads; ++i) {
            pthread_create(&workers_[i], nullptr, worker_routine, this);
        }
    }

    ~ThreadPool() {
        pthread_mutex_lock(&queue_lock_);
        stop_ = true;
        pthread_mutex_unlock(&queue_lock_);
        pthread_cond_broadcast(&cv_);
        for (size_t i = 0; i < workers_.size(); ++i) {
            pthread_join(workers_[i], nullptr);
        }
        pthread_mutex_destroy(&queue_lock_);
        pthread_cond_destroy(&cv_);
    }

    template<class F>
    void enqueue(F&& f) {
        pthread_mutex_lock(&queue_lock_);
        tasks_.emplace(std::forward<F>(f));
        pthread_mutex_unlock(&queue_lock_);
        pthread_cond_signal(&cv_);
    }
};
