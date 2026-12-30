#ifndef API_HPP
#define API_HPP

#include <ctime>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>
#include <curl/curl.h>

#include "sig.hpp"
#include "../types/headers_data.hpp"

#include <string>
#include <vector>

// stores reply, just the body 
size_t write_body(char* data, size_t size, size_t count, void* out);

using GET = std::string;
using PUT = std::string;

/*
------------ KALSHI HEADER ------------------
GET /trade-api/v2/portfolio/balance?limit=5 HTTP/1.1
Host: external-api.kalshi.com
User-Agent: curl/8.5.0
Accept: 
KALSHI-ACCESS-KEY: test-key-id
KALSHI-ACCESS-TIMESTAMP: 1798660848578
KALSHI-ACCESS-SIGNATURE: AHikI+ia8S0O...DxaAw==
*/

class API {
        API();
        std::time_t get_curr_time();
        std::string construct_request();
        void        get_request();
        void        put_request();
    private:
        
        // websocket of something

};

#endif