#ifndef PORTFOLIO_DATA_HPP
#define PORTFOLIO_DATA_HPP

#include <atomic>
#include <vector>
#include <cstdint>

#include "../types/contract_data.hpp"

#define FRESH 0
#define DIRTY 1

struct Portfolio {
    std::vector<ContractVariants> contracts;

    std::uint64_t available_balance  = 0;  // = cash - used_margin       // update AFTER buying or selling
    std::uint64_t used_margin        = 0;
    std::int64_t  unrealized_pnl     = 0;// held positions profit/loss // this will have to update EVERYTIME // exists for caching purposes
    std::int64_t  realized_pnl       = 0;// sold positions profit/loss // this will have to update AFTER selling
    
    std::uint64_t update_used_margin() { 
        std::uint64_t total_cost = 0;
        for (auto& c : contracts) {
            total_cost += c.total_cost;
        }
        return total_cost;
    }        // sum of total trade cost    // update AFTER buying or selling 
    // we'll use this later for caching 
    bool dirty_upnl    = FRESH;
    bool dirty_umargin = FRESH;
};

#endif