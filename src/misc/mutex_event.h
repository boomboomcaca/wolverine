/**
 * @file mutex_event.h
 * @author Chen Peng
 * @brief Mutex event class supporting auto reset and manual reset and timeout.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef MISC_MUTEX_EVENT_H__
#define MISC_MUTEX_EVENT_H__

#include <chrono>
#include <condition_variable>
#include <mutex>

namespace misc {
    class MutexEvent {
      public:
        MutexEvent(bool auto_reset = false, bool signaled = false);
        virtual ~MutexEvent();

      public:
        void set();
        void reset();
        void wait();
        bool wait(uint32_t timeout);

      private:
        std::mutex __mutex;
        std::condition_variable __cv;
        bool __signaled;
        bool __auto_reset;
    };
}

#endif