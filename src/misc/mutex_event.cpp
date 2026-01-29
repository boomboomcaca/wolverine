#include "mutex_event.h"

namespace misc {
    MutexEvent::MutexEvent(bool auto_reset, bool signaled)
        : __mutex(),
          __cv(),
          __signaled(signaled),
          __auto_reset(auto_reset) {
    }

    MutexEvent::~MutexEvent() {}

    void MutexEvent::set() {
        std::unique_lock<std::mutex> lock(__mutex);
        __signaled = true;
        __cv.notify_one();
    }

    void MutexEvent::reset() {
        std::unique_lock<std::mutex> lock(__mutex);
        __signaled = false;
    }

    void MutexEvent::wait() {
        std::unique_lock<std::mutex> lock(__mutex);
        __cv.wait(lock, [this] { return this->__signaled; });
        if (__auto_reset) {
            __signaled = false;
        }
    }

    bool MutexEvent::wait(uint32_t timeout) {
        std::unique_lock<std::mutex> lock(__mutex);
        bool result = __cv.wait_for(lock, std::chrono::milliseconds(timeout), [this] { return this->__signaled; });
        if (result && __auto_reset) {
            __signaled = false;
        }
        return result;
    }
}