#ifndef CONNECT_HPP
#define CONNECT_HPP

#include <cstdlib>
#include <ctime>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>

#include "sig.hpp"
#include "../types/headers_data.hpp"

#include <string>
#include <vector>

class API {
        API();
        std::time_t get_curr_time();
        std::string construct_request();
        void        get_request();
        void        put_request();
    private:
        std::string const ID = std::getenv("API_ID");

};

#endif