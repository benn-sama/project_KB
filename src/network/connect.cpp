#include "network/connect.hpp"

API::API() {}

std::time_t API::get_curr_time() {
    return std::time(nullptr);
}

