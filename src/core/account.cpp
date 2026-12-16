#include "core/account.hpp"
#include "types/portfolio_data.hpp"
#include <cstdint>

model::Account::Account(std::string name, std::uint32_t id) {
    name = name;
    id = id;
    for (int i = 0; i < 100; ++i) {
        available_ids.push(i);
    }

    p = Portfolio();
}

std::uint64_t model::Account::assign_cid() {
    uint64_t cid = available_ids.top();
    available_ids.pop();
    return cid;
}