#ifndef PORTFOLIO_DATA_HPP
#define PORTFOLIO_DATA_HPP

#include <vector>
#include <cstdint>

#include "../types/contract_data.hpp"


struct Portfolio {
    std::vector<Contract> pos;    // actual pos

    double available_balance = 0.00;  // = cash - used_margin       // update AFTER buying or selling
    double used_margin       = 0.00;        // sum of total trade cost    // update AFTER buying or selling 
    double total_equity      = 0.00;// sum of all moneys          // this will have to update EVERYTIME // we can also assume that only this if toggled on or off as well
    double unrealized_pnl    = 0.00;// held positions profit/loss // this will have to update EVERYTIME
    double realized_pnl      = 0.00;// sold positions profit/loss // this will have to update AFTER selling
    
    std::uint32_t total_open_pos = 0; // total number of open_pos
};


#endif