#ifndef CONTRACT_DATA_HPP
#define CONTRACT_DATA_HPP

#include <cstdint>
#include <string>
#include <cmath>
#include <ctime>

////////// HELPER FUNCTIONS ///////////////

inline double round_two_decimals(double x) {
    double scaled = x * 100.0;
    double eps    = 1e-9 + std::fabs(scaled) * 1e-15;   // tolerance grows with the value
    return std::floor(scaled + eps) / 100.0;
}

//////////////// HELPER FUNCTIONS END //////////////////

struct Contract {
    std::string name;
    time_t timestamp;
    double cost;
    double current_price;
    std::uint32_t total_shares;

    double get_pnl() { return round_two_decimals(cost - current_price); }
};

#endif