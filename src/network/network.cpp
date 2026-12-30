#include "network/network.hpp"
#include "network/sig.hpp"

Network::Network() {
    std::stringstream pem;
    pem << std::ifstream(_KEY).rdbuf();
    key = load_private_key(pem.str());
}