#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP

#include <cstdint>
#include <stack>
#include <string>
#include <unordered_map>

#include "../types/portfolio_data.hpp"

namespace model {
    /*
    Represent an account of user (model).
    This is not thread safe and needs to implement thread safe standards
    */
    class Account {
        public:
            Account(std::string name, std::uint32_t id);
            std::uint64_t assign_cid();
            void add_cid(std::uint64_t cid);
            void remove_contract_from_cache(std::uint64_t cid);
            void add_contract_to_cache(std::uint64_t cid);
            void add_name_to_mapper(std::string name, uint64_t cid);

            Portfolio     p;
            std::string   name;
            std::uint32_t id;
            /*
            id_mapper returns all contract ids belonging to one name
            */
            std::unordered_map<std::string, std::vector<uint64_t>> id_mapper;
            std::stack<std::uint64_t> available_ids; // available ids to assign to contracts

            /*
            b_contract_cache:
              Holds currently bought contracts using their cid. Stores cids.
              This tracks exactly what is bought
            
            b_contract_index:
              Maps cid -> index location
            */
            std::vector<std::uint64_t> b_contract_cache;
            std::unordered_map<std::uint64_t, std::uint64_t> b_contract_index;

    };
};

#endif