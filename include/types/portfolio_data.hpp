#ifndef PORTFOLIO_DATA_HPP
#define PORTFOLIO_DATA_HPP

#include <atomic>
#include <vector>
#include <cstdint>

#include "../types/contract_data.hpp"


struct Portfolio {
    std::vector<ContractVariants> contracts;

    std::uint64_t available_balance  = 0;  // = cash - used_margin       // update AFTER buying or selling
    std::int64_t  realized_pnl       = 0;// sold positions profit/loss // this will have to update AFTER selling
    
    std::uint64_t used_margin() { 
        std::uint64_t total_cost = 0;
        for (auto& c : contracts) {
            if (c.active) total_cost += c.sell_cost(c.total_shares);
        }
        return total_cost;
    }        // sum of total trade cost    // update AFTER buying or selling 
    // we'll use this later for caching 

    std::int64_t u_pnl() {
        std::int64_t upnl = 0;
        for (auto& c : contracts) {
            upnl += c.get_unrealized_pnl();
        }
        return upnl;
    }
};

#endif