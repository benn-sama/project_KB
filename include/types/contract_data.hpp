#ifndef CONTRACT_DATA_HPP
#define CONTRACT_DATA_HPP

#include <cstdint>
#include <string>
#include <ctime>
#include <atomic>

#define FRESH 0
#define DIRTY 1

struct ContractGroups;

// query contracts
struct Contract {
    time_t        time_obtained = std::time(nullptr);
    std::string   name          = "NULL";
    std::uint32_t fee           = 0;
    std::uint64_t curr_price    = 0;
    bool        pos; // NO = 0; YES = 1
};

// bought contracts
struct ContractVariants {
    time_t time_bought  = std::time(nullptr);
    bool pos; // NO = 0; YES = 1

    // identifications
    std::string name = "NULL";
    static inline std::atomic<int> id = 0;

    // numbers baby
    std::uint64_t price_bought = 0;
    std::uint32_t fee          = 0;
    std::uint64_t total_cost   = 0;
    std::int64_t  curr_price   = 0; // per contract if multiple contracts
    std::int64_t  unrealized_pnl = 0;

    std::uint32_t total_shares = 0;

    bool dirty_price = FRESH; // this will change when price needs to be updateds

    std::int64_t get_unrealized_pnl() { return total_cost - (curr_price * total_shares); } // prolly can make this faster with dirty bits and what not
    ContractVariants() { ++id; }
    ~ContractVariants() { --id;}
};

#endif