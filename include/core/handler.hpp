#ifndef HANDLER_HPP
#define HANDLER_HPP


#include "core/boundedbuffer.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

template <typename T>
class Handler {
    public:
        void push_ticker(T item);
        void pop_ticker();
    private:
        // network stuff right here baby
        BoundedBuffer<T>                                            _buffer;
        std::unordered_map<std::string, std::uint64_t>              _latest_price;
        std::unordered_map<std::string, std::vector<std::uint64_t>> _historic_price;
        std::vector<std::uint64_t>                                  _top_n_price;
};

#endif