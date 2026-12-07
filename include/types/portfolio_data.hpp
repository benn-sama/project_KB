#ifndef PORTFOLIO_DATA_HPP
#define PORTFOLIO_DATA_HPP

#include <vector>
#include <cstdint>

#include "../types/contract_data.hpp"


struct Portfolio {
    std::vector<Contract> pos;    // actual pos

    double cash_balance;       // = cash_balance + (realized_pnl) : how much cash at time t
    double used_margin;        // sum of total trade cost
    double available_balance;  // = cash_balance - used_margin : also available cash to trade with
    
    double unrealized_pnl;     // held positions profit/loss
    double realized_pnl;       // sold positions profit/loss
    
    std::uint32_t total_open_pos; // total number of open_pos
};

inline double total_equity(const Portfolio& p);
inline double available_balance(const Portfolio& p);
inline double used_margin(const Portfolio& p);

#endif