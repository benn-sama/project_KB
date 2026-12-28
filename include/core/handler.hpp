#ifndef HANDLER_HPP
#define HANDLER_HPP


#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class Handler {
    public:
    private:
        std::unordered_map<std::string, std::uint64_t>              latest_price;
        std::unordered_map<std::string, std::vector<std::uint64_t>> historic_price;
        std::vector<std::uint64_t>                                  top_n_price;
};

#endif