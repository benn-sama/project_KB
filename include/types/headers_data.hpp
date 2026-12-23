#ifndef HEADERS_DATA_HPP
#define HEADERS_DATA_HPP

#include <ctime>
#include <string>

namespace Kalshi {
    struct Header {
        std::string kalshi_id;
        std::time_t kalshi_time;
        std::string kalshi_sig_request;
    };
}

#endif