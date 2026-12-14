#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "../types/portfolio_data.hpp"

namespace model {
    /*
    Represent an account of user.
    This is not thread safe and needs to implement thread safe standards
    */
    class Account {
        public:
            Portfolio     p;
            std::string   name;
            std::uint32_t id;
    };
};

#endif