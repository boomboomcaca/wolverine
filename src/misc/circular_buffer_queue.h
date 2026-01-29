#ifndef MISC_CIRCULAR_BUFFER_QUEUE_H__
#define MISC_CIRCULAR_BUFFER_QUEUE_H__

#include "semaphore.h"
#include <cstdint>
#include <memory>
#include <mutex>

namespace misc {
    class CircularBufferQueue {
      public:
        CircularBufferQueue(int32_t total_buffer_size = -1);
        virtual ~CircularBufferQueue();
        CircularBufferQueue(const CircularBufferQueue &) = delete;
        CircularBufferQueue &operator=(const CircularBufferQueue &) = delete;

      public:
        void set_frame_size(uint32_t buffer_size);
        bool push(uint8_t *buffer, uint32_t buffer_size);
        bool pop(uint8_t *buffer, uint32_t buffer_size);
        void clear();

      private:
        const uint32_t __total_buffer_size;
        uint32_t __available_buffer_size;
        uint32_t __read_offset;
        uint32_t __write_offset;
        uint32_t __max_buffer_size;
        uint32_t __frame_size;
        std::unique_ptr<uint8_t[]> __buffer;

      private:
        std::mutex __mutex;
        Semaphore __semaphore;
    };
}

#endif