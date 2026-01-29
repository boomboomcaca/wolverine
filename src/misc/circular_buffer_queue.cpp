#include "circular_buffer_queue.h"
#include "mutex_lock.h"
#include <cstring>

namespace misc {
    CircularBufferQueue::CircularBufferQueue(int32_t total_buffer_size)
        : __total_buffer_size(total_buffer_size <= 0 ? 1024 * 1024 * 24 : total_buffer_size),
          __available_buffer_size(0),
          __read_offset(0),
          __write_offset(0),
          __max_buffer_size(0),
          __frame_size(0),
          __mutex(),
          __semaphore(0),
          __buffer(nullptr) {
        __buffer = std::unique_ptr<uint8_t[]>(new uint8_t[__total_buffer_size]);
        std::memset(__buffer.get(), 0, __total_buffer_size);
    }

    CircularBufferQueue::~CircularBufferQueue() {}

    void CircularBufferQueue::set_frame_size(uint32_t buffer_size) {
        MutexLock lock(__mutex);
        if (__frame_size == buffer_size) {
            return;
        }
        __frame_size = buffer_size;

        __available_buffer_size = 0;
        __read_offset = 0;
        __write_offset = 0;
        if (buffer_size == 0) {
            __max_buffer_size = 0;
        } else {
            __max_buffer_size = __total_buffer_size - __total_buffer_size % buffer_size;
        }
        __semaphore.reset();
    }

    bool CircularBufferQueue::push(uint8_t *buffer, uint32_t buffer_size) {
        MutexLock lock(__mutex);
        if (__frame_size == 0 || (buffer_size % __frame_size) != 0) {
            return false;
        }

        auto available_frame_count = (__max_buffer_size - __write_offset) / __frame_size;
        auto current_frame_count = buffer_size / __frame_size;
        if (available_frame_count > current_frame_count) {
            std::memcpy(__buffer.get() + __write_offset, buffer, buffer_size);
            __write_offset += buffer_size;
        } else {
            auto available_buffer_size = available_frame_count * __frame_size;
            std::memcpy(__buffer.get() + __write_offset, buffer, available_buffer_size);
            auto remaining_buffer_size = buffer_size - available_buffer_size;
            if (available_frame_count < current_frame_count) {
                std::memcpy(__buffer.get(), buffer + available_buffer_size, remaining_buffer_size);
            }
            __write_offset = remaining_buffer_size;
        }
        __available_buffer_size += buffer_size;

        __semaphore.release(current_frame_count);
        return true;
    }

    bool CircularBufferQueue::pop(uint8_t *buffer, uint32_t buffer_size) {
        MutexLock lock(__mutex);
        if (__frame_size != buffer_size || __available_buffer_size < buffer_size) {
            return false;
        }

        if (!__semaphore.wait(20)) {
            return false;
        }

        if (__available_buffer_size >= __max_buffer_size) {
            if (__write_offset > __read_offset) {
                __read_offset = __write_offset;
                __available_buffer_size = __max_buffer_size;
            }
        }

        auto remaining_read_size = static_cast<int32_t>(__read_offset + buffer_size - __total_buffer_size) % static_cast<int32_t>(__total_buffer_size);
        if (remaining_read_size > 0) {
            std::memcpy(buffer, __buffer.get() + __read_offset, buffer_size - remaining_read_size);
            __read_offset = 0;
            std::memcpy(buffer, __buffer.get() + __read_offset, remaining_read_size);
            __read_offset += remaining_read_size;
        } else {
            std::memcpy(buffer, __buffer.get() + __read_offset, buffer_size);
            __read_offset += buffer_size;
        }
        // if (__read_offset >= __total_buffer_size) {
        //     __read_offset = 0;
        // }
        __read_offset %= __total_buffer_size;
        __available_buffer_size -= buffer_size;

        return true;
    }

    void CircularBufferQueue::clear() {
        MutexLock lock(__mutex);
        __available_buffer_size = 0;
        __read_offset = 0;
        __write_offset = 0;
        __max_buffer_size = 0;
        __frame_size = 0;
        __semaphore.reset();
    }
}