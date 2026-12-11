#include "../include/core/broker.hpp"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
#include "types/contract_data.hpp"
#include "types/portfolio_data.hpp"
#include <concepts>
#include <cstdint>


Broker::Broker() {
    account.push_back({});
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

absl::Status Broker::withdraw_cash(std::uint32_t const id, double const cash) {
    if (cash > 10'000.00) {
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

    
    if (round_two_decimals(p_acc.available_balance - contract.curr_price) < 0.00) {
        return absl::InvalidArgumentError(
            absl::StrCat("ERROR: INSUFFICIENT BALANCE\nCURRENT BALANCE: ", p_acc.available_balance)
        );
    }

    owned_contracts.push_back(construct_contract(contract, total_shares));
    // needs to update available_balance
    // needs to update unrealized_pnl
    // needs to update used_margin
}

// test pls
absl::Status Broker::sell_contract(std::uint32_t const id, Contract const contract, std::uint32_t total_shares) {
    // needs to check it if deadass exists
    // bro think he a scammer
    // needs to update realized_pnl
    // needs to update available_balance
    // needs to update used_margin
}

// test pls
double const Broker::available_balance(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;

    double const balance = p_acc.available_balance;
    return balance;
}

// test pls
std::uint32_t const Broker::used_margin(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.used_margin;
}

// test pls
double const Broker::total_equity(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    double x = p_acc.available_balance + p_acc.unrealized_pnl;
    return x;
}

// test pls
double const Broker::unrealized_pnl(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    std::vector<ContractVariants>& contracts = p_acc.contracts;

    double upnl = 0.00;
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
    cv.total_cost = cv.price_bought * total_shares;

    return cv;
}