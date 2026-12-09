#ifndef BROKER_HPP
#define BROKER_HPP

#include "./account.hpp"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"
#include "types/contract_data.hpp"
#include "types/portfolio_data.hpp"

#include <cstdint>
#include <vector>

class Broker {
    public:
        Broker();
        absl::Status add_account(model::Account acc);
        absl::Status deposit_cash(std::uint32_t const id, std::int32_t const cash);
        absl::Status withdraw_cash(std::uint32_t const id, double const cash);
        absl::Status buy_contract(std::uint32_t const id, Contract const contract);
        absl::Status sell_contract(std::uint32_t const id, Contract const contract);
        
        // get other info
        double const  available_balance(std::uint32_t id);
        std::uint32_t const  used_margin(std::uint32_t id);
        double const  total_equity(std::uint32_t id);
        double const  unrealized_pnl(std::uint32_t id);
        double const  realized_pnl(std::uint32_t id);
        std::uint32_t total_open_pos(std::uint32_t id);

        double const calc_upnl(std::vector<Contract>& contracts);

    private:
        std::vector<model::Account> account;
};

#endif