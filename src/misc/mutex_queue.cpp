#ifdef MISC_MUTEX_QUEUE_H__

// #include "mutex_queue.h"

template <typename T>
MutexQueue<T>::MutexQueue(int maximum_count)
    : __maximum_count(maximum_count) {}

template <typename T>
MutexQueue<T>::~MutexQueue() {}

// namespace misc {
template <typename T>
void MutexQueue<T>::push(const T &value) {
    std::unique_lock<std::mutex> lock(__mutex);
    if (__maximum_count != -1 && static_cast<int32_t>(__queue.size()) >= __maximum_count) {
        __queue.pop();
    }
    __queue.push(value);
    lock.unlock();
    __cv.notify_one();
}

template <typename T>
void MutexQueue<T>::pop(T &value) {
    std::unique_lock<std::mutex> lock(__mutex);
    __cv.wait(lock, [this] { return !__queue.empty(); });
    value = __queue.front();
    __queue.pop();
}

template <typename T>
bool MutexQueue<T>::pop(T &value, uint32_t timeout) {
    std::unique_lock<std::mutex> lock(__mutex);
    if (!__cv.wait_for(lock, std::chrono::milliseconds(timeout), [this] { return !__queue.empty(); })) {
        return false;
    }
    value = __queue.front();
    __queue.pop();
    return true;
}

template <typename T>
bool MutexQueue<T>::empty() const {
    std::lock_guard<std::mutex> lock(__mutex);
    return __queue.empty();
}

template <typename T>
size_t MutexQueue<T>::size() const {
    return __queue.size();
}
// }

#endif