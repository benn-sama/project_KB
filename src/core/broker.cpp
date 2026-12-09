#include "../include/core/broker.hpp"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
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

absl::Status Broker::buy_contract(std::uint32_t const id, Contract const contract) {
    Portfolio& p_acc = account[id].p;
    // needs to check if bro got money
    p_acc.pos.push_back(contract);
    // needs to update available_balance
    // needs to update unrealized_pnl
    // needs to update used_margin
}

absl::Status Broker::sell_contract(std::uint32_t const id, Contract const contract) {
    // needs to check it if deadass exists
    // bro think he a scammer
    // needs to update realized_pnl
    // needs to update available_balance
    // needs to update used_margin
}

double const Broker::available_balance(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;

    double const balance = p_acc.available_balance;
    return balance;
}

std::uint32_t const Broker::used_margin(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    return p_acc.used_margin;
}

double const Broker::total_equity(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    double x = p_acc.available_balance + p_acc.unrealized_pnl;
    return x;
}

double const Broker::unrealized_pnl(std::uint32_t id) {
    Portfolio& p_acc = account[id].p;
    std::vector<Contract>& contracts = p_acc.pos;

    if (p_acc.dirty_upnl) {
        p_acc.unrealized_pnl = calc_upnl(contracts);
        p_acc.dirty_upnl = FRESH;
    }

    return p_acc.unrealized_pnl;
}