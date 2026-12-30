#ifndef NETWORK_HPP
#define NETWORK_HPP

#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <fstream>
#include <sstream>

#include "sig.hpp"


// using ThreadPool = std::vector<std::unique_ptr<Thread>> pool;

class Network {
    public:
        Network();
    private:
        std::string _KEY = std::getenv("API_KEY");
        std::string _ID = std::getenv("API_ID");
        PKey key;
    private:
};

#endif