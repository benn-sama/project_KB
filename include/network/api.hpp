#ifndef API_HPP
#define API_HPP

#include <cstdlib>
#include <ctime>
#include <memory>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>

#include "sig.hpp"
#include "../types/headers_data.hpp"

#include <string>
#include <vector>

/*
------------ KALSHI HEADER ------------------
- API KEY ID
- CURRENT TIME
- API SIG/KEY
*/

class API {
        API();
        std::time_t get_curr_time();
        std::string construct_request();
        void        get_request();
        void        put_request();
    private:
        std::string const         _ID = std::getenv("API_ID");
        // websocket of something

};

#endif