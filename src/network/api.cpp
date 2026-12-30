#include "network/api.hpp"

size_t write_body(char* data, size_t size, size_t count, void* out) {
    static_cast<std::string*>(out)->append(data, size * count);
    return size * count;
}

API::API() {}

std::time_t API::get_curr_time() {
    return std::time(nullptr);
}

std::string API::construct_request() {
    return "needs work";
}

void API::get_request() {

}

void API::put_request() {

}