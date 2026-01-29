/**
 * @file mutex_queue.h
 * @author Chen Peng
 * @brief Thread-safe queue class.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef MISC_MUTEX_QUEUE_H__
#define MISC_MUTEX_QUEUE_H__

#include <condition_variable>
#include <mutex>
#include <queue>

namespace misc {
    template <typename T>
    class MutexQueue {
      public:
        MutexQueue(int32_t maximum_count = -1);
        virtual ~MutexQueue();

      public:
        void push(const T &value);
        bool pop(T &value, uint32_t timeout);
        void pop(T &value);
        bool empty() const;
        size_t size() const;

      private:
        mutable std::mutex __mutex;
        int32_t __maximum_count;
        std::queue<T> __queue;
        std::condition_variable __cv;
    };

#include "mutex_queue.cpp"
}

#endif