/**
 * @file semaphore.h
 * @author Chen Peng
 * @brief Thread-safe semaphore class.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef MISC_SEMAPHORE_H__
#define MISC_SEMAPHORE_H__

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>

namespace misc {
    class Semaphore {
      public:
        Semaphore(uint32_t count = 0, uint32_t maximum = UINT32_MAX);
        virtual ~Semaphore();

      public:
        void release(uint32_t count = 1);
        void wait();
        bool wait(uint32_t timeout);
        void reset();

      private:
        std::mutex __mutex;
        std::condition_variable __cv;
        uint32_t __count;
        uint32_t __maximum;
    };
}

#endif