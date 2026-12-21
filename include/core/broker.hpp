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
        absl::Status init_contract_buffer(std::vector<ContractVariants>& c_acc);
        absl::Status add_account(std::string const name, std::uint32_t const id);
        absl::Status deposit_cash(std::uint32_t const id, std::int32_t const cash);
        absl::Status withdraw_cash(std::uint32_t const id, std::int32_t const cash);
        absl::Status buy_contract(std::uint32_t const id, Contract const contract,std::uint32_t const fee, std::uint32_t const buying_shares);
        absl::Status sell_contract(std::uint32_t const id, std::uint64_t const cid, std::uint32_t const fee, std::uint32_t selling_shares, bool const sell_all = false);
        absl::Status sell_all_same_contracts(std::uint32_t const id, std::string const c_name, std::uint32_t const fee);
        
        // get other info
        std::uint64_t const  available_balance(std::uint32_t id);
        std::uint32_t const  used_margin(std::uint32_t id);
        std::uint64_t const  total_equity(std::uint32_t id);
        
        std::int64_t const  unrealized_pnl(std::uint32_t id);
        std::int64_t const  realized_pnl(std::uint32_t id);

        std::uint32_t total_open_pos(std::uint32_t id);

        std::vector<ContractVariants> const get_bought_contracts(std::uint32_t const id);

    private:
        std::uint32_t next_id = 0;
        std::vector<model::Account> account;
        ContractVariants const construct_contract(Contract const contract, std::uint32_t total_shares, std::uint64_t const cid);
        std::vector<Contract> watchlist;
};

#endif