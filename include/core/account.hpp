#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include <string>
#include <sys/types.h>

#include "./portfolio.hpp"

#define INVAL_BAL  0 // Invalid Balance
#define INSUFF_BAL 1 // Insufficient Balance

namespace user {
    /*
    Represent an account of user.
    This is not thread safe and needs to implement thread safe standards
    */
    class Account {
        public:
            Account();

            Account(std::string name, double cash_balance) {
                name = "Kitasan Black";
            }
            
            void deposit_cash(u_int64_t amount);
            void withdraw_cash(u_int64_t amount);
            // sell_contract(); // sells a contract and removes it
            // buy_contract();  // buys a contract and adds it

            /*/////////////////////////////////////////////////////////
            Getters
            *//////////////////////////////////////////////////////////
            double get_cash_balance();
            double get_total_equity();
            double get_used_margin();
            double get_available_balance();
            double get_unrealized_pnl();
            double get_realized_pnl();
            std::vector<Contract> get_contracts();
        private:
            std::string name;
            Portfolio _portfolio;
    };
};
#endif