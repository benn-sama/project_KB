#include "core/account.hpp"
#include "types/portfolio_data.hpp"
#include <cstdint>

model::Account::Account(std::string name, std::uint32_t id) {
    this->name = name;
    this->id = id;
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

void model::Account::add_cid(std::uint64_t cid) {
    available_ids.push(cid);
}

void model::Account::remove_contract_from_cache(std::uint64_t cid) {
    auto it = b_contract_index.find(cid);
    if (it == b_contract_index.end()) return;          // or return an absl::Status

    std::size_t const   pos  = it->second;
    std::uint64_t const last = b_contract_cache.back();
    b_contract_cache[pos]    = last;                     // move last into the hole
    b_contract_index[last]   = pos;
    b_contract_cache.pop_back();
    b_contract_index.erase(cid);                       // after the update, so last == cid works too
}

void model::Account::add_contract_to_cache(std::uint64_t cid) {
    b_contract_cache.push_back(cid);
    b_contract_index[cid] = b_contract_cache.size() - 1;
}

void model::Account::add_name_to_mapper(std::string name, uint64_t cid) {
    id_mapper[name].push_back(cid);
}