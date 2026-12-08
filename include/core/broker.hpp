#ifndef BROKER_HPP
#define BROKER_HPP

#include "./account.hpp"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"

#include <cstdint>
#include <vector>

class Broker {
    public:
        Broker();
        absl::Status add_account(model::Account acc);
        absl::Status deposit_cash(std::uint32_t id, double cash);
        absl::Status withdraw_cash(std::uint32_t id, double cash);
        absl::Status buy_contract(std::uint32_t id, Contract contract);
        absl::Status sell_contract(std::uint32_t id, Contract contract);
        
        // get other info
    private:
        std::vector<model::Account> account;
};

#endif