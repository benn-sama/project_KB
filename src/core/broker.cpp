#include "../include/core/broker.hpp"
#include "absl/status/status.h"
#include "absl/strings/str_cat.h"
#include "types/portfolio_data.hpp"
#include <cstdint>


Broker::Broker() {

}

absl::Status Broker::deposit_cash(std::uint32_t const id, double const cash) {
    Portfolio& p_acc         = account[id].p;

    if (cash <= 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("DEPOSIT IS EQUAL TO OR LESS THAN" , cash)
        );
    };

    p_acc.available_balance += cash;
}

absl::Status Broker::withdraw_cash(std::uint32_t const id, double const cash) {
    Portfolio& p_acc = account[id].p;

    if (cash > 10'000) {
        return absl::InvalidArgumentError(
            absl::StrCat("WITHDRAWAL IS GREATER THAN 10,000", cash)
        );
    }
    
    if (p_acc.available_balance - cash < 0) {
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
}

absl::Status Broker::sell_contract(std::uint32_t const id, Contract const contract) {
    // needs to check it it deadass exists
    // bro think he a scammer
}