#include "core/boundedbuffer.hpp"
#include <mutex>
#include <optional>

template <typename T>

// producer
bool BoundedBuffer<T>::push(T item) {
    // push back head, 
    {
        std::unique_lock lock(_m);
        _notFull.wait(lock, [&] { return _buffer.size() < _CAPACITY || _closed; });
        if (_closed) return false;
        _buffer.push(std::move(item));
    }
    _notEmpty.notify_one();
    return true;
}

// consumer
template <typename T>
std::optional<T> BoundedBuffer<T>::pop() {
    std::optional<T>  item;
    // pop tail, one thread at a time
    {
        std::unique_lock lock(_m);
        _notEmpty.wait(lock, [&] { return !_buffer.empty() || _closed; });
        if (_buffer.empty()) return std::nullopt;
        item.emplace(std::move(_buffer.front()));
        _buffer.pop();
    }
    _notFull.notify_one();
    return item;
}

template <typename T>
void BoundedBuffer<T>::close() {
    {
        std::lock_guard lock(_m);
        _closed = true;
    }
    _notEmpty.notify_all();
    _notFull.notify_all();
}