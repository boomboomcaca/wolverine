/**
 * @file mutex_lock.h
 * @author Chen Peng
 * @brief Mutex lock class.
 * @version 0.1
 * @date 2023-05-08
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef MISC_MUTEX_LOCK_H__
#define MISC_MUTEX_LOCK_H__

#include <mutex>

namespace misc {
    class MutexLock {
      public:
        MutexLock(std::mutex &mutex);
        virtual ~MutexLock();

      private:
        std::mutex &__mutex;
    };
}

#endif