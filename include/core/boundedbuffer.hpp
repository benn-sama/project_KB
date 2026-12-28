#ifndef BOUNDEDBUFFER_HPP
#define BOUNDEDBUFFER_HPP

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <queue>

template <typename T>
class BoundedBuffer {
    public:
        bool push(T item);
        std::optional<T> pop();
        void close();

    private:
        const std::size_t       _CAPACITY;
        std::queue<T>           _buffer;
        std::mutex              _m;
        bool                    _closed = false;
        std::condition_variable _notEmpty, _notFull; // consumer, producer
};

#endif