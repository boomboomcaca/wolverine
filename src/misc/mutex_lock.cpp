#include "mutex_lock.h"

namespace misc {
    MutexLock::MutexLock(std::mutex &mutex) : __mutex(mutex) {
        __mutex.lock();
    }

    MutexLock::~MutexLock() {
        __mutex.unlock();
    }
}