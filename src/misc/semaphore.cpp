#include "semaphore.h"

namespace misc {
    Semaphore::Semaphore(uint32_t count, uint32_t maximum)
        : __count(count),
          __maximum(maximum) {}

    Semaphore::~Semaphore() {}

    void Semaphore::release(uint32_t count) {
        std::unique_lock<std::mutex> lock(__mutex);
        if (__count + count > __maximum) {
            __count = __maximum;
        } else {
            __count += count;
        }
        __cv.notify_all();
    }

    void Semaphore::wait() {
        std::unique_lock<std::mutex> lock(__mutex);
        __cv.wait(lock, [this] { return this->__count > 0; });
        __count--;
    }

    bool Semaphore::wait(uint32_t timeout) {
        std::unique_lock<std::mutex> lock(__mutex);
        bool result = __cv.wait_for(lock, std::chrono::milliseconds(timeout), [this] { return this->__count > 0; });
        if (result) {
            __count--;
        }
        return result;
    }

    void Semaphore::reset() {
        std::unique_lock<std::mutex> lock(__mutex);
        __count = 0;
    }
}