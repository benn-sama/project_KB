#include <random>
#include "../include/types/portfolio_data.hpp"

inline double total_equity(const Portfolio& p) { 
    double x = p.cash_balance + p.unrealized_pnl + p.realized_pnl;
    return round_two_decimals(x);
}

inline double available_balance(const Portfolio& p) {
    double x = p.cash_balance - p.used_margin;
    return round_two_decimals(x);
}

inline double used_margin(const Portfolio& p) {
    
}