#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include <cstdint>
#include <stack>
#include <string>
#include <unordered_map>

#include "../types/portfolio_data.hpp"

namespace model {
    /*
    Represent an account of user (model).
    This is not thread safe and needs to implement thread safe standards
    */
    class Account {
        public:
            Account(std::string name, std::uint32_t id);
            std::uint64_t assign_cid();

            Portfolio     p;
            std::string   name;
            std::uint32_t id;
            std::unordered_map<std::string, std::vector<uint64_t>> id_mapper;
            std::stack<std::uint64_t> available_ids;
    };
};

#endif