#ifndef CONTRACT_DATA_HPP
#define CONTRACT_DATA_HPP

#include <cstdint>
#include <string>
#include <cmath>
#include <ctime>
#include <atomic>
#include <vector>

inline double round_two_decimals(double x) {
    double scaled = x * 100.0;
    double eps    = 1e-9 + std::fabs(scaled) * 1e-15;   // tolerance grows with the value
    return std::floor(scaled + eps) / 100.0;
}

struct ContractGroups;

// query contracts
struct Contract {
    time_t      time_obtained = std::time(nullptr);
    std::string name     = "NULL";
    double      curr_price;
    bool        pos; // NO = 0; YES = 1
};

// bought contracts
struct ContractVariants {
    time_t        time_bought  = std::time(nullptr);
    bool pos; // NO = 0; YES = 1

    // identifications
    std::string name = "NULL";
    static inline std::atomic<int> id = 0;

    // numbers baby
    double price_bought = 0.00;
    double total_cost = 0.00;

    std::uint32_t total_shares = 0;

    double unrealized_pnl() { return round_two_decimals(total_cost - price_bought); }
    ContractVariants() { ++id; }
    ~ContractVariants() { --id;}
};

#endif