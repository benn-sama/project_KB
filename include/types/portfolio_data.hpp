#ifndef PORTFOLIO_DATA_HPP
#define PORTFOLIO_DATA_HPP

#include <vector>
#include <cstdint>

#include "../types/contract_data.hpp"

#define FRESH 0
#define DIRTY 1

struct Portfolio {
    std::vector<Contract> pos;    // actual pos

    double available_balance  = 0.00;  // = cash - used_margin       // update AFTER buying or selling
    std::uint32_t used_margin = 0.00;        // sum of total trade cost    // update AFTER buying or selling 
    double unrealized_pnl     = 0.00;// held positions profit/loss // this will have to update EVERYTIME
    double realized_pnl       = 0.00;// sold positions profit/loss // this will have to update AFTER selling
    
    // we'll use this later for caching 
    bool dirty_upnl = FRESH;
};

#endif