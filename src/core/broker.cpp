#include "../include/core/broker.hpp"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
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
    if (p_acc.available_balance - cash <= 0.00) {
        return absl::InvalidArgumentError(
            absl::StrCat("WITHDRAWAL IS LESS THAN 0:", cash)
        );
    }

    p_acc.available_balance -= cash;
    return absl::OkStatus();
}

// test pls
absl::Status Broker::buy_contract(std::uint32_t const id, Contract const contract, std::uint32_t const total_shares) {
    Portfolio& p_acc = account[id].p;
    std::vector<ContractVariants>& owned_contracts = p_acc.contracts;

    // checks for sufficient funds
    if (std::int64_t(p_acc.available_balance - contract.curr_price) < 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: INSUFFICIENT BALANCE\nCURRENT BALANCE: ", p_acc.available_balance)
        );
    }

    
    std::uint64_t cid = account[id].assign_cid();
    
    ContractVariants c = construct_contract(contract, total_shares, cid); 
    account[id].id_mapper[contract.name].push_back(cid); // update name -> cids
    // update stats baby
    p_acc.available_balance -= c.total_cost;

    owned_contracts.push_back(c);

    return absl::OkStatus();
}

// test pls
absl::Status Broker::sell_contract(std::uint32_t const id, std::string const c_name, std::uint64_t const cid, std::uint32_t const total_shares) {
    auto it = account[id].id_mapper.find(c_name);
    if (it == account[id].id_mapper.end()) {
        // return error here
    }

    std::vector<std::uint64_t> value = it->second;
    for (int i = value[0]; i < value.size(); ++i) {
        if (cid == value[i]) {
            break;
        }
    }

    
    // needs to check it if deadass exists
    // bro think he a scammer

    // needs to update realized_pnl
    // needs to update available_balance
    return absl::UnimplementedError("sell_contract not implemented");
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
    cv.pos          = contract.pos; 
    cv.price_bought = contract.curr_price;
    cv.total_shares = total_shares;
    cv.fee          = contract.fee;
    cv.total_cost   = cv.price_bought * total_shares + cv.fee;
    cv.curr_price   = contract.curr_price;

    return cv;
}

// need to test
std::vector<ContractVariants> const Broker::get_bought_contracts(std::uint32_t const id) {
    const Portfolio& p_acc = account[id].p;
    return p_acc.contracts;
}