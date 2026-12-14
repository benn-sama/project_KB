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

absl::Status Broker::add_account(std::string const name) {
    model::Account acc = {.name = name, .id = next_id};
    ++next_id;

    // some type of error check can be here or something
    account.push_back(acc);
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
absl::Status Broker::buy_contract(std::uint32_t const id, Contract const contract, std::uint32_t total_shares) {
    Portfolio& p_acc = account[id].p;
    std::vector<ContractVariants>& owned_contracts = p_acc.contracts;

    // checks for sufficient funds
    if (std::int64_t(p_acc.available_balance - contract.curr_price) < 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: INSUFFICIENT BALANCE\nCURRENT BALANCE: ", p_acc.available_balance)
        );
    }

    ContractVariants c = construct_contract(contract, total_shares);

    // update stats baby
    p_acc.available_balance -= c.total_cost;
    p_acc.dirty_umargin      = DIRTY; // because of fee
    p_acc.dirty_upnl         = DIRTY;

    owned_contracts.push_back(c);

    return absl::OkStatus();
}

// test pls
absl::Status Broker::sell_contract(std::uint32_t const id, Contract const contract, std::uint32_t total_shares) {
    // needs to check it if deadass exists
    // bro think he a scammer
    // needs to update realized_pnl
    // needs to update available_balance
    // needs to update used_margin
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
    return p_acc.dirty_umargin ? p_acc.update_used_margin() : p_acc.used_margin;
}

// test pls
std::uint64_t const Broker::total_equity(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.available_balance + p_acc.unrealized_pnl;
}

// test pls
std::int64_t const Broker::unrealized_pnl(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    std::vector<ContractVariants>& contracts = p_acc.contracts;

    std::uint64_t upnl = 0;
    for (auto& c: contracts) {
        upnl += c.unrealized_pnl();
    }

    return upnl;
}

// test pls
ContractVariants const Broker::construct_contract(const Contract contract, std::uint32_t total_shares) {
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