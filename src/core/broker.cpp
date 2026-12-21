#include "../include/core/broker.hpp"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
#include "core/account.hpp"
#include "types/contract_data.hpp"
#include "types/portfolio_data.hpp"
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <vector>


Broker::Broker() {
}

absl::Status Broker::add_account(std::string const name, std::uint32_t id) {
    // some type of error check can be here or something
    account.push_back(model::Account(name, id));
    Portfolio& p_acc = account[id].p;
    std::vector<ContractVariants>& c_acc = p_acc.contracts;

    return init_contract_buffer(c_acc); // returns an eror or an ok status
}

// fills up contracts vector with "empty" Contracts
absl::Status Broker::init_contract_buffer(std::vector<ContractVariants>& c_acc) {
    for (int i = 0; i < 100; ++i) {
        c_acc.push_back(ContractVariants{});
    }

    return absl::OkStatus();
}

absl::Status Broker::deposit_cash(std::uint32_t const id, std::int32_t const cash) {
    if (cash < 10) {
        return absl::InvalidArgumentError(
            absl::StrCat("DEPOSIT LESS THAN 10:" , cash)
        );
    };

    Portfolio& p_acc         = account[id].p;
    p_acc.available_balance += cash; 
    return absl::OkStatus();
}

absl::Status Broker::withdraw_cash(std::uint32_t const id, std::int32_t const cash) {
    if (cash > 10'000) {
        return absl::InvalidArgumentError(
            absl::StrCat("WITHDRAWAL IS GREATER THAN 10,000:", cash)
        );
    }

    Portfolio& p_acc = account[id].p;    
    if (std::int64_t(p_acc.available_balance) - cash < 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("WITHDRAWAL IS LESS THAN 0:", cash)
        );
    }

    p_acc.available_balance -= cash;
    return absl::OkStatus();
}

// test pls
absl::Status Broker::buy_contract(std::uint32_t const id, Contract const contract, std::uint32_t const fee, std::uint32_t const buying_shares) {
    model::Account& acc                            = account[id];
    Portfolio& p_acc                               = acc.p;
    std::vector<ContractVariants>& owned_contracts = p_acc.contracts;

    std::int64_t total_cost = contract.curr_price * buying_shares + fee;
    // checks for sufficient funds
    if ((std::int64_t)p_acc.available_balance - total_cost < 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: INSUFFICIENT BALANCE\nCURRENT BALANCE: ", p_acc.available_balance)
        );
    }

    if (buying_shares == 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: SHARES TO BUY IS ZERO", buying_shares)
        );
    }
    // assign contract id and create contract variant
    std::uint64_t cid  = acc.assign_cid(); 
    ContractVariants c = construct_contract(contract, buying_shares, cid); 

    acc.add_name_to_mapper(contract.name, cid);
    // update stats baby
    p_acc.available_balance -= total_cost;
    // actual buy here

    owned_contracts[cid] = c;
    acc.add_contract_to_cache(cid);

    return absl::OkStatus();
}

// test pls
absl::Status Broker::sell_contract(std::uint32_t const id, std::uint64_t const cid, std::uint32_t const fee, std::uint32_t selling_shares, bool const sell_all) {
    // error check somewhere around here or something
    // needs to check it if deadass exists
    // bro think he a scammer
    model::Account&   acc   = account[id];
    Portfolio&        p_acc = acc.p;
    ContractVariants& c_acc = p_acc.contracts[cid];

    if (selling_shares > c_acc.total_shares) {
       return absl::InvalidArgumentError(
        absl::StrCat("ERROR: SHARES TO SELL EXCEED TOTAL CONTRACT SHARES: ", selling_shares)
       );
    }

    if (sell_all) {
        selling_shares = c_acc.total_shares;
    }
    
    if (!p_acc.contracts[cid].active) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: CONTRACT DOES NOT EXIST: CID: ", cid)
        );
    }

    std::int64_t total_sell_cost = c_acc.sell_cost(selling_shares) - fee;
    std::int64_t upnl            = total_sell_cost - (c_acc.price_bought * selling_shares);
    p_acc.available_balance     += total_sell_cost; 
    p_acc.realized_pnl          += upnl;
    c_acc.total_shares          -= selling_shares;
    if (c_acc.total_shares == 0) {
        // clears cid from id_mapper (maps name -> vector of cid)
        auto& cids = acc.id_mapper[c_acc.name];
        cids.erase(std::remove(cids.begin(), cids.end(), cid), cids.end());
        if (cids.empty()) acc.id_mapper.erase(c_acc.name);

        c_acc = ContractVariants{};
        acc.remove_contract_from_cache(cid);
        acc.add_cid(cid);
    }

    return absl::OkStatus();
}

absl::Status Broker::sell_all_same_contracts(std::uint32_t const id, std::string const c_name, std::uint32_t const fee) {
    auto it = account[id].id_mapper.find(c_name);
    if (it == account[id].id_mapper.end()) {
        return absl::NotFoundError(absl::StrCat("ERROR: NO CONTRACTS NAMED: ", c_name));
    }

    std::vector<std::uint64_t> const contracts = it->second;   // copy; `it` may be invalid after the first sell
    for (std::uint64_t const cid : contracts) {                 // iterate the copy
        if (!sell_contract(id, cid, fee, 0, true).ok()) {         // fee, selling_shares, sell_all
            return absl::InvalidArgumentError("ERROR: SELLING ALL SHARES PROVIDED AN ERROR");
        }
    }

    account[id].id_mapper.erase(c_name);   // no-op now; sell_contract already erased it
    return absl::OkStatus();
}

// test pls
std::uint64_t const Broker::available_balance(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.available_balance;
}

// test pls
std::uint32_t const Broker::used_margin(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.used_margin();
}

// test pls
std::uint64_t const Broker::total_equity(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    
    return p_acc.available_balance + p_acc.u_pnl();
}

// test pls
std::int64_t const Broker::unrealized_pnl(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;

    return p_acc.u_pnl();
}

std::int64_t const Broker::realized_pnl(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.realized_pnl;
}

// test pls
ContractVariants const Broker::construct_contract(const Contract contract, std::uint32_t total_shares, std::uint64_t const cid) {
    ContractVariants cv = ContractVariants();
    cv.name         = contract.name;
    cv.id           = cid;
    cv.pos          = contract.pos; 
    cv.price_bought = contract.curr_price;
    cv.total_shares = total_shares;
    cv.curr_price   = contract.curr_price;
    cv.active       = YES;

    return cv;
}

// need to test
std::vector<ContractVariants> const Broker::get_bought_contracts(std::uint32_t const id) {
    const model::Account& acc   = account[id];
    const Portfolio&      p_acc = acc.p;
    const std::vector<ContractVariants>& c_acc = p_acc.contracts;
    
    std::vector<ContractVariants> contracts;
    for (int i = 0; i < acc.b_contract_cache.size(); ++i) {
        contracts.push_back(c_acc[acc.b_contract_cache[i]]);
    }
    
    return contracts;
}