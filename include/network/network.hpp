#ifndef NETWORK_HPP
#define NETWORK_HPP

#include <memory>
#include <string>
#include <thread>
#include <vector>


// using ThreadPool = std::vector<std::unique_ptr<Thread>> pool;

class Network {
    public:
        std::string return_k_header();
        
    private:
         std::string         _ID = std::getenv("API_ID");
    private:
};

#endif