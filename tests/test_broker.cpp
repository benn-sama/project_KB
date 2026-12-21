#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"
#include "absl/status/status.h"
#include "core/account.hpp"
#include "core/broker.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <optional>
#include <set>
#include <string>
#include <vector>

// TESTS CREATED BY CLAUDE -- NEEDS HUMAN REVIEW
// All money values are in CENTS (e.g. 99'295 == $992.95).
//
// API under test:
//   buy_contract (id, Contract, fee, buying_shares)
//   sell_contract(id, cid, fee, selling_shares, sell_all)
//   sell_all_same_contracts(id, name, total_shares)
//
// CALLER ASSUMPTIONS (Broker/Account are backend-only; callers are trusted):
//   C1  Account ids are added in order 0, 1, 2, ... and never repeated.
//   C2  Every cid passed to sell_contract() came from get_bought_contracts()
//       for the same account.
//   C3  Every name passed to sell_all_same_contracts() is currently held.
//   C4  An account never holds more than 100 open contracts (buffer size).
//   C5  Cash amounts passed in are non-negative.
//   So no test feeds invalid ids, cids, names or negative amounts. The rules the
//   Broker itself enforces (minimum deposit, withdrawal cap, sufficient balance,
//   zero-share buys, overselling, selling a closed contract) are still tested.
//
// ASSUMED SEMANTICS (the code does not pin these down; change the expected
// values here if your intended behaviour differs):
//   A1  ContractVariants::id is the cid that sell_contract() takes.
//   A2  Buying n shares at price p with fee f costs  p*n + f.
//   A3  Selling n shares at curr_price c with fee f credits  c*n - f  to the balance.
//   A4  Selling n shares realizes  (c - price_bought)*n - f.  The buy fee is not
//       part of realized pnl (ContractVariants has no field to remember it).
//   A5  Unrealized pnl of a position is  (curr_price - price_bought) * total_shares.
//   A6  used_margin is the sum of curr_price * total_shares over open positions.
//   A7  A position with 0 shares left is closed: not listed, cid freed.
//   A8  sell_all == true ignores selling_shares. sell_all_same_contracts sells
//       with fee 0 and ignores its total_shares argument.
//   A9  The Broker never lets the balance go below zero.

namespace {

constexpr std::uint64_t kBufferSize = 100;   // Broker::init_contract_buffer / Account ctor

// cents -> "992.95" (two decimal places, for readable test output only)
std::string dollars(std::int64_t cents) {
    bool const          neg = cents < 0;
    std::uint64_t const abs = neg ? static_cast<std::uint64_t>(-(cents + 1)) + 1
                                  : static_cast<std::uint64_t>(cents);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%s%llu.%02llu", neg ? "-" : "",
                  static_cast<unsigned long long>(abs / 100),
                  static_cast<unsigned long long>(abs % 100));
    return buf;
}

Contract make_contract(std::string const& name, std::uint64_t price, bool pos) {
    Contract c;
    c.name       = name;
    c.curr_price = price;
    c.pos        = pos;
    return c;
}

// adds account 0 and account 1, funds account 0
void setup_broker(Broker& b, std::uint32_t funding_cents) {
    {
        absl::Status s = b.add_account("account_0", 0);   // id 0
        CAPTURE(s.ToString());
        INFO("ERROR: Adding account 0 should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }
    {
        absl::Status s = b.add_account("account_1", 1);   // id 1
        CAPTURE(s.ToString());
        INFO("ERROR: Adding account 1 should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }
    {
        absl::Status s = b.deposit_cash(0, funding_cents);
        CAPTURE(s.ToString(), dollars(funding_cents));
        INFO("ERROR: Funding deposit should succeed\n ERROR: Broker::deposit_cash");
        REQUIRE(s.ok());
    }
}

void require_variant_equal(ContractVariants const& a, ContractVariants const& b) {
    INFO("ERROR: ContractVariants data inconsistent between calls\n ERROR: struct ContractVariants");
    CHECK(a.time_bought == b.time_bought);
    CHECK(a.active == b.active);
    CHECK(a.pos == b.pos);
    CHECK(a.name == b.name);
    CHECK(a.id == b.id);
    CHECK(a.price_bought == b.price_bought);
    CHECK(a.curr_price == b.curr_price);
    CHECK(a.total_shares == b.total_shares);
}

void require_variant_matches_contract(ContractVariants const& cv, Contract const& c, std::uint32_t shares) {
    CAPTURE(cv.name, c.name, cv.total_shares, shares,
            dollars(cv.price_bought), dollars(cv.curr_price), dollars(c.curr_price));
    INFO("ERROR: ContractVariants not initialized from Contract\n ERROR: Broker::construct_contract");
    CHECK(cv.name == c.name);
    CHECK(cv.pos == c.pos);
    CHECK(cv.active == YES);
    CHECK(cv.price_bought == c.curr_price);
    CHECK(cv.curr_price == static_cast<std::int64_t>(c.curr_price));
    CHECK(cv.total_shares == shares);
    CHECK(cv.time_bought >= c.time_obtained);
}

// first listed contract with this name, if any
std::optional<ContractVariants> find_named(Broker& b, std::uint32_t acc, std::string const& name) {
    auto const v  = b.get_bought_contracts(acc);
    auto const it = std::find_if(v.begin(), v.end(),
                                 [&](ContractVariants const& cv) { return cv.name == name; });
    if (it == v.end()) return std::nullopt;
    return *it;
}

// cid of the first listed contract with this name (A1)
std::uint64_t cid_of(Broker& b, std::uint32_t acc, std::string const& name) {
    auto const cv = find_named(b, acc, name);
    CAPTURE(name, acc);
    INFO("ERROR: Expected contract not held\n ERROR: Broker::get_bought_contracts");
    REQUIRE(cv.has_value());
    return cv->id;
}

std::multiset<std::string> names_of(Broker& b, std::uint32_t acc) {
    std::multiset<std::string> out;
    for (auto const& cv : b.get_bought_contracts(acc)) out.insert(cv.name);
    return out;
}

struct Snapshot {
    std::uint64_t                 balance;
    std::int64_t                  realized;
    std::vector<ContractVariants> contracts;
};

Snapshot snapshot(Broker& b, std::uint32_t acc) {
    return {b.available_balance(acc), b.realized_pnl(acc), b.get_bought_contracts(acc)};
}

void require_unchanged(Snapshot const& before, Snapshot const& after) {
    CAPTURE(dollars(before.balance), dollars(after.balance),
            dollars(before.realized), dollars(after.realized));
    INFO("ERROR: Call changed account state\n ERROR: Broker state");
    CHECK(before.balance == after.balance);
    CHECK(before.realized == after.realized);
    REQUIRE(before.contracts.size() == after.contracts.size());
    for (std::size_t i = 0; i < before.contracts.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before.contracts[i], after.contracts[i]);
    }
}

// b_contract_index[b_contract_cache[pos]] == pos for every pos, and no extra keys
void require_cache_consistent(model::Account const& acc) {
    CAPTURE(acc.b_contract_cache.size(), acc.b_contract_index.size());
    INFO("ERROR: b_contract_index out of sync with b_contract_cache\n ERROR: model::Account cache");
    REQUIRE(acc.b_contract_index.size() == acc.b_contract_cache.size());
    for (std::size_t pos = 0; pos < acc.b_contract_cache.size(); ++pos) {
        std::uint64_t const cid = acc.b_contract_cache[pos];
        CAPTURE(pos, cid);
        auto const it = acc.b_contract_index.find(cid);
        REQUIRE(it != acc.b_contract_index.end());
        CHECK(static_cast<std::uint64_t>(it->second) == pos);
    }
}

std::multiset<std::uint64_t> cache_cids(model::Account const& acc) {
    return {acc.b_contract_cache.begin(), acc.b_contract_cache.end()};
}

} // namespace

// ============================================================================
// model::Account
// ============================================================================

TEST_CASE("Account: constructor stores name and id", "[account]") {
    model::Account acc("alice", 7);
    CAPTURE(acc.name, acc.id);
    INFO("ERROR: Constructor parameters shadow members (name = name; id = id;)\n ERROR: model::Account::Account");
    CHECK(acc.name == "alice");
    CHECK(acc.id == 7);
}

TEST_CASE("Account: provides one distinct cid per buffer slot", "[account][cid]") {
    model::Account acc("cid", 0);
    std::set<std::uint64_t> ids;
    for (std::uint64_t i = 0; i < kBufferSize; ++i) {
        std::uint64_t const cid = acc.assign_cid();
        CAPTURE(i, cid);
        INFO("ERROR: assign_cid returned an id outside the contract buffer\n ERROR: model::Account::assign_cid");
        CHECK(cid < kBufferSize);
        ids.insert(cid);
    }
    CAPTURE(ids.size());
    INFO("ERROR: assign_cid returned duplicate ids\n ERROR: model::Account::assign_cid");
    CHECK(ids.size() == kBufferSize);
}

TEST_CASE("Account: add_cid makes the cid the next one assigned", "[account][cid]") {
    model::Account acc("cid", 0);
    std::uint64_t const first  = acc.assign_cid();
    std::uint64_t const second = acc.assign_cid();
    CAPTURE(first, second);
    CHECK(first != second);

    acc.add_cid(first);
    std::uint64_t const reused = acc.assign_cid();
    CAPTURE(reused);
    INFO("ERROR: Freed cid not reused\n ERROR: model::Account::add_cid / assign_cid");
    CHECK(reused == first);
}

TEST_CASE("Account: add_name_to_mapper groups cids by name in order", "[account][mapper]") {
    model::Account acc("mapper", 0);
    acc.add_name_to_mapper("SAME", 5);
    acc.add_name_to_mapper("OTHER", 6);
    acc.add_name_to_mapper("SAME", 9);

    INFO("ERROR: id_mapper contents wrong\n ERROR: model::Account::add_name_to_mapper");
    REQUIRE(acc.id_mapper.count("SAME") == 1);
    REQUIRE(acc.id_mapper.count("OTHER") == 1);
    CHECK(acc.id_mapper.at("SAME") == std::vector<std::uint64_t>({5, 9}));
    CHECK(acc.id_mapper.at("OTHER") == std::vector<std::uint64_t>({6}));
}

// cids deliberately larger than the cache size, so indexing the cache with a
// cid instead of a position would go out of range.

TEST_CASE("Account Cache: add keeps insertion order and index", "[account][cache]") {
    model::Account acc("cache", 0);
    for (std::uint64_t cid : {10, 20, 30}) acc.add_contract_to_cache(cid);

    INFO("ERROR: add_contract_to_cache order wrong\n ERROR: model::Account::add_contract_to_cache");
    CHECK(acc.b_contract_cache == std::vector<std::uint64_t>({10, 20, 30}));
    require_cache_consistent(acc);
}

TEST_CASE("Account Cache: remove first element", "[account][cache]") {
    model::Account acc("cache", 0);
    for (std::uint64_t cid : {10, 20, 30}) acc.add_contract_to_cache(cid);
    acc.remove_contract_from_cache(10);

    INFO("ERROR: Removing first cid broke cache\n ERROR: model::Account::remove_contract_from_cache");
    CHECK(cache_cids(acc) == std::multiset<std::uint64_t>({20, 30}));
    CHECK(acc.b_contract_index.count(10) == 0);
    require_cache_consistent(acc);
}

TEST_CASE("Account Cache: remove middle element", "[account][cache]") {
    model::Account acc("cache", 0);
    for (std::uint64_t cid : {10, 20, 30}) acc.add_contract_to_cache(cid);
    acc.remove_contract_from_cache(20);

    INFO("ERROR: Removing middle cid broke cache\n ERROR: model::Account::remove_contract_from_cache");
    CHECK(cache_cids(acc) == std::multiset<std::uint64_t>({10, 30}));
    CHECK(acc.b_contract_index.count(20) == 0);
    require_cache_consistent(acc);
}

TEST_CASE("Account Cache: remove last element", "[account][cache]") {
    model::Account acc("cache", 0);
    for (std::uint64_t cid : {10, 20, 30}) acc.add_contract_to_cache(cid);
    acc.remove_contract_from_cache(30);

    INFO("ERROR: Removing last cid broke cache\n ERROR: model::Account::remove_contract_from_cache");
    CHECK(cache_cids(acc) == std::multiset<std::uint64_t>({10, 20}));
    CHECK(acc.b_contract_index.count(30) == 0);
    require_cache_consistent(acc);
}

TEST_CASE("Account Cache: remove only element clears cache and index", "[account][cache]") {
    model::Account acc("cache", 0);
    acc.add_contract_to_cache(42);
    acc.remove_contract_from_cache(42);

    INFO("ERROR: Removing the only cid left data behind\n ERROR: model::Account::remove_contract_from_cache");
    CHECK(acc.b_contract_cache.empty());
    CHECK(acc.b_contract_index.empty());
}

TEST_CASE("Account Cache: long add/remove sequence keeps invariant", "[account][cache]") {
    model::Account acc("cache", 0);
    std::multiset<std::uint64_t> expected;
    for (std::uint64_t cid = 100; cid < 120; ++cid) {
        acc.add_contract_to_cache(cid);
        expected.insert(cid);
    }
    for (std::uint64_t cid : {105, 100, 119, 110, 111, 101, 118}) {
        CAPTURE(cid);
        acc.remove_contract_from_cache(cid);
        expected.erase(cid);
        CHECK(cache_cids(acc) == expected);
        require_cache_consistent(acc);
    }
    acc.add_contract_to_cache(105);
    expected.insert(105);
    CHECK(cache_cids(acc) == expected);
    require_cache_consistent(acc);
}

// ============================================================================
// add_account
// ============================================================================

TEST_CASE("Add Account: new account starts empty", "[broker][add_account]") {
    Broker b;
    {
        absl::Status s = b.add_account("fresh", 0);
        CAPTURE(s.ToString());
        INFO("ERROR: Adding account should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)),
            dollars(b.unrealized_pnl(0)), dollars(b.total_equity(0)), dollars(b.used_margin(0)));
    INFO("ERROR: New account should have no cash, positions or pnl\n ERROR: Broker::add_account");
    CHECK(b.available_balance(0) == 0);
    CHECK(b.realized_pnl(0) == 0);
    CHECK(b.unrealized_pnl(0) == 0);
    CHECK(b.total_equity(0) == 0);
    CHECK(b.used_margin(0) == 0);
    CHECK(b.get_bought_contracts(0).empty());
}

// ============================================================================
// deposit_cash / withdraw_cash / available_balance
// ============================================================================

TEST_CASE("Broker Deposit Cash", "[broker][deposit]") {
    Broker b;
    REQUIRE(b.add_account("account_0", 0).ok());
    {
        absl::Status s = b.deposit_cash(0, 500);
        CAPTURE(s.ToString());
        INFO("ERROR: Valid deposit should succeed\n ERROR: Broker::deposit_cash");
        CHECK(s.ok());
    }
    {
        absl::Status s = b.deposit_cash(0, 10);
        CAPTURE(s.ToString());
        INFO("ERROR: Deposit of 10 should succeed\n ERROR: Broker::deposit_cash");
        CHECK(s.ok());
    }
    {
        absl::Status s = b.deposit_cash(0, 0);
        CAPTURE(s.ToString());
        INFO("ERROR: Zero deposit should fail\n ERROR: Broker::deposit_cash");
        CHECK_FALSE(s.ok());
    }
    {
        absl::Status s = b.deposit_cash(0, 9);
        CAPTURE(s.ToString());
        INFO("ERROR: Deposit below the 10 minimum should fail\n ERROR: Broker::deposit_cash");
        CHECK_FALSE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)));
    INFO("ERROR: Balance should be 5.00 + 0.10 = 5.10\n ERROR: Broker::deposit_cash");
    CHECK(b.available_balance(0) == 510);
}

TEST_CASE("Broker Withdraw Cash", "[broker][withdraw]") {
    Broker b;
    REQUIRE(b.add_account("account_0", 0).ok());
    REQUIRE(b.deposit_cash(0, 20'000).ok());
    {
        absl::Status s = b.withdraw_cash(0, 500);
        CAPTURE(s.ToString());
        INFO("ERROR: Valid withdrawal should succeed\n ERROR: Broker::withdraw_cash");
        CHECK(s.ok());
    }
    {
        absl::Status s = b.withdraw_cash(0, 10'000);
        CAPTURE(s.ToString());
        INFO("ERROR: Withdrawal of exactly 10,000 should succeed\n ERROR: Broker::withdraw_cash");
        CHECK(s.ok());
    }
    {
        absl::Status s = b.withdraw_cash(0, 10'001);
        CAPTURE(s.ToString());
        INFO("ERROR: Withdrawal over 10,000 should fail\n ERROR: Broker::withdraw_cash");
        CHECK_FALSE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)));
    INFO("ERROR: Balance should be 200.00 - 5.00 - 100.00 = 95.00\n ERROR: Broker::withdraw_cash");
    CHECK(b.available_balance(0) == 9'500);
}

TEST_CASE("Withdraw Cash: more than balance fails", "[broker][withdraw]") {
    Broker b;
    REQUIRE(b.add_account("account_0", 0).ok());
    REQUIRE(b.deposit_cash(0, 5'000).ok());
    {
        absl::Status s = b.withdraw_cash(0, 5'001);
        CAPTURE(s.ToString());
        INFO("ERROR: Withdrawal above balance should fail (unsigned wrap-around?)\n ERROR: Broker::withdraw_cash");
        CHECK_FALSE(s.ok());
    }
    CAPTURE(dollars(b.available_balance(0)));
    CHECK(b.available_balance(0) == 5'000);
}

TEST_CASE("Withdraw Cash: exactly the balance succeeds", "[broker][withdraw]") {
    Broker b;
    REQUIRE(b.add_account("account_0", 0).ok());
    REQUIRE(b.deposit_cash(0, 5'000).ok());
    {
        absl::Status s = b.withdraw_cash(0, 5'000);
        CAPTURE(s.ToString());
        INFO("ERROR: Withdrawing the whole balance should succeed\n ERROR: Broker::withdraw_cash");
        CHECK(s.ok());
    }
    CAPTURE(dollars(b.available_balance(0)));
    CHECK(b.available_balance(0) == 0);
}

TEST_CASE("Withdraw Cash: over-limit withdrawal leaves balance untouched", "[broker][withdraw]") {
    Broker b;
    REQUIRE(b.add_account("account_0", 0).ok());
    REQUIRE(b.deposit_cash(0, 20'000).ok());
    REQUIRE_FALSE(b.withdraw_cash(0, 10'001).ok());

    CAPTURE(dollars(b.available_balance(0)));
    CHECK(b.available_balance(0) == 20'000);
}

TEST_CASE("Available Balance: accounts are isolated", "[broker][available_balance]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 2'000).ok());
    REQUIRE(b.withdraw_cash(1, 500).ok());

    CAPTURE(dollars(b.available_balance(0)), dollars(b.available_balance(1)));
    CHECK(b.available_balance(0) == 100'000);
    CHECK(b.available_balance(1) == 1'500);
}

// ============================================================================
// buy_contract
// ============================================================================

TEST_CASE("Buy Contract: valid purchase deducts price * shares + fee", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    // cost = 45 * 10 + 2 = 452  ($4.52)
    {
        absl::Status s = b.buy_contract(0, make_contract("AAPL_YES", 45, true), 2, 10);
        CAPTURE(s.ToString());
        INFO("ERROR: Valid purchase should succeed\n ERROR: Broker::buy_contract");
        REQUIRE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)));
    {
        INFO("ERROR: Balance not reduced by price * shares + fee\n ERROR: Broker::buy_contract");
        CHECK(b.available_balance(0) == 100'000 - 452);
    }
    {
        INFO("ERROR: Purchased contract not stored\n ERROR: Broker::buy_contract");
        CHECK(b.get_bought_contracts(0).size() == 1);
    }
}

TEST_CASE("Buy Contract: multiple purchases accumulate", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    // 30*5+1 = 151, 70*3+3 = 213, 10*100+0 = 1'000  -> 1'364
    REQUIRE(b.buy_contract(0, make_contract("A", 30, true),  1, 5).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 70, false), 3, 3).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 10, true),  0, 100).ok());

    CAPTURE(dollars(b.available_balance(0)));
    INFO("ERROR: Balance inconsistent after multiple purchases\n ERROR: Broker::buy_contract");
    CHECK(b.available_balance(0) == 100'000 - 1'364);
    CHECK(b.get_bought_contracts(0).size() == 3);
}

TEST_CASE("Buy Contract: zero balance fails and leaves state untouched", "[broker][buy_contract]") {
    Broker b;
    REQUIRE(b.add_account("empty_account", 0).ok());
    Snapshot const before = snapshot(b, 0);

    {
        absl::Status s = b.buy_contract(0, make_contract("BROKE", 50, true), 1, 1);
        CAPTURE(s.ToString(), dollars(b.available_balance(0)));
        INFO("ERROR: Purchase with zero balance should fail (int64 - uint64 is unsigned, never < 0)\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
        CHECK(s.code() == absl::StatusCode::kInvalidArgument);
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Buy Contract: price above balance fails", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    Snapshot const before = snapshot(b, 0);

    {
        absl::Status s = b.buy_contract(0, make_contract("EXPENSIVE", 100'001, true), 0, 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase above balance should fail\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Buy Contract: price * shares above balance fails", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    Snapshot const before = snapshot(b, 0);

    // one share (500.00) fits, three (1,500.00) do not
    {
        absl::Status s = b.buy_contract(0, make_contract("MULTI", 50'000, true), 0, 3);
        CAPTURE(s.ToString());
        INFO("ERROR: Balance check ignores share count\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Buy Contract: fee pushing cost above balance fails", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    Snapshot const before = snapshot(b, 0);

    // cost = 100'000 * 1 + 1 = 100'001
    {
        absl::Status s = b.buy_contract(0, make_contract("FEE", 100'000, true), 1, 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Balance check ignores fee\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Buy Contract: cost exactly equal to balance succeeds", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    // 99'995 * 1 + 5 = 100'000
    {
        absl::Status s = b.buy_contract(0, make_contract("EXACT", 99'995, true), 5, 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase equal to balance should succeed\n ERROR: Broker::buy_contract");
        REQUIRE(s.ok());
    }
    CAPTURE(dollars(b.available_balance(0)));
    CHECK(b.available_balance(0) == 0);
    CHECK(b.get_bought_contracts(0).size() == 1);
}

TEST_CASE("Buy Contract: zero shares fails and charges nothing", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    Snapshot const before = snapshot(b, 0);

    {
        absl::Status s = b.buy_contract(0, make_contract("ZERO", 40, true), 2, 0);
        CAPTURE(s.ToString());
        INFO("ERROR: Zero-share purchase should fail\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Buy Contract: purchases are isolated per account", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 50'000).ok());
    Snapshot const before_1 = snapshot(b, 1);

    REQUIRE(b.buy_contract(0, make_contract("ISO", 25, false), 1, 4).ok());

    INFO("ERROR: Purchase on account 0 affected account 1\n ERROR: Broker::buy_contract");
    require_unchanged(before_1, snapshot(b, 1));
}

TEST_CASE("Buy Contract: each held contract gets a unique id", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        REQUIRE(b.buy_contract(0, make_contract("UID", 10, true), 0, 1).ok());
    }

    std::set<std::uint64_t> ids;
    for (auto const& cv : b.get_bought_contracts(0)) ids.insert(cv.id);
    CAPTURE(ids.size());
    INFO("ERROR: ContractVariants::id not unique\n ERROR: Broker::construct_contract");
    CHECK(ids.size() == 5);
}

TEST_CASE("Buy Contract: a full buffer of contracts can be held", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    for (std::uint64_t i = 0; i < kBufferSize; ++i) {
        CAPTURE(i);
        REQUIRE(b.buy_contract(0, make_contract("MANY_" + std::to_string(i), 1, true), 0, 1).ok());
    }

    CAPTURE(dollars(b.available_balance(0)), b.get_bought_contracts(0).size());
    INFO("ERROR: Not every purchase stored / charged\n ERROR: Broker::buy_contract");
    CHECK(b.get_bought_contracts(0).size() == kBufferSize);
    CHECK(b.available_balance(0) == 100'000 - kBufferSize);
}

// ============================================================================
// ContractVariants construction
// ============================================================================

TEST_CASE("ContractVariants: fields copied from Contract", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract          c      = make_contract("CV_YES", 42, true);
    std::time_t const before = std::time(nullptr);
    REQUIRE(b.buy_contract(0, c, 3, 25).ok());
    std::time_t const after = std::time(nullptr);

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    require_variant_matches_contract(v[0], c, 25);

    CAPTURE(v[0].time_bought, before, after);
    INFO("ERROR: time_bought not set at purchase time\n ERROR: struct ContractVariants");
    CHECK(v[0].time_bought >= before);
    CHECK(v[0].time_bought <= after);
}

TEST_CASE("ContractVariants: NO position preserved", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract c = make_contract("CV_NO", 58, false);
    REQUIRE(b.buy_contract(0, c, 1, 9).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    require_variant_matches_contract(v[0], c, 9);
    CHECK(v[0].pos == false);
}

TEST_CASE("ContractVariants: each variant matches its own Contract", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract c1 = make_contract("FIRST",  10, true);
    Contract c2 = make_contract("SECOND", 20, false);
    Contract c3 = make_contract("THIRD",  30, true);
    REQUIRE(b.buy_contract(0, c1, 1, 10).ok());
    REQUIRE(b.buy_contract(0, c2, 2, 20).ok());
    REQUIRE(b.buy_contract(0, c3, 3, 30).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 3);
    require_variant_matches_contract(v[0], c1, 10);
    require_variant_matches_contract(v[1], c2, 20);
    require_variant_matches_contract(v[2], c3, 30);
}

TEST_CASE("ContractVariants: curr_price is per variant and per contract", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    REQUIRE(b.buy_contract(0, make_contract("SAME", 20, true), 1, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME", 65, true), 1, 50).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 2);
    CAPTURE(dollars(v[0].curr_price), dollars(v[1].curr_price));
    INFO("ERROR: curr_price shared between variants or multiplied by shares\n ERROR: struct ContractVariants");
    CHECK(v[0].curr_price == 20);
    CHECK(v[1].curr_price == 65);
}

// ============================================================================
// get_bought_contracts
// ============================================================================

TEST_CASE("Get Bought Contracts: empty for new account", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);
    INFO("ERROR: New account should own no contracts\n ERROR: Broker::get_bought_contracts");
    CHECK(b.get_bought_contracts(0).empty());
}

TEST_CASE("Get Bought Contracts: returns contracts in purchase order", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);

    std::vector<std::string> const names = {"ALPHA", "BETA", "GAMMA", "DELTA"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        CAPTURE(i, names[i]);
        REQUIRE(b.buy_contract(0, make_contract(names[i], 10 * (i + 1), i % 2 == 0), 1,
                               static_cast<std::uint32_t>(i + 1)).ok());
    }

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == names.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        CAPTURE(i, v[i].name, names[i]);
        INFO("ERROR: Contracts out of order\n ERROR: Broker::get_bought_contracts");
        CHECK(v[i].name == names[i]);
        CHECK(v[i].total_shares == i + 1);
    }
}

TEST_CASE("Get Bought Contracts: repeated calls return identical data", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("X", 40, true),  2, 5).ok());
    REQUIRE(b.buy_contract(0, make_contract("Y", 60, false), 1, 8).ok());

    (void)b.used_margin(0);
    (void)b.unrealized_pnl(0);
    (void)b.total_equity(0);
    require_unchanged(snapshot(b, 0), snapshot(b, 0));
}

TEST_CASE("Get Bought Contracts: returned vector is a copy", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("ORIG", 50, true), 2, 4).ok());

    auto v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    v[0].name         = "TAMPERED";
    v[0].total_shares = 999;
    v[0].curr_price   = 12'345;
    v.clear();

    auto const fresh = b.get_bought_contracts(0);
    INFO("ERROR: Returned vector aliases internal state\n ERROR: Broker::get_bought_contracts");
    REQUIRE(fresh.size() == 1);
    CHECK(fresh[0].name == "ORIG");
    CHECK(fresh[0].total_shares == 4);
    CHECK(fresh[0].curr_price == 50);
}

TEST_CASE("Get Bought Contracts: accounts are isolated", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("ACC0",   10, true),  1, 1).ok());
    REQUIRE(b.buy_contract(1, make_contract("ACC1_A", 20, false), 1, 2).ok());
    REQUIRE(b.buy_contract(1, make_contract("ACC1_B", 30, true),  1, 3).ok());

    CHECK(names_of(b, 0) == std::multiset<std::string>({"ACC0"}));
    CHECK(names_of(b, 1) == std::multiset<std::string>({"ACC1_A", "ACC1_B"}));
}

TEST_CASE("Get Bought Contracts: remaining contracts listed after the first is sold", "[broker][get_bought_contracts][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("A", 10, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 20, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 30, true), 0, 1).ok());

    REQUIRE(b.sell_contract(0, cid_of(b, 0, "A"), 0, 0, true).ok());

    INFO("ERROR: Sold contract still listed\n ERROR: Broker::get_bought_contracts / Broker::sell_contract");
    CHECK(names_of(b, 0) == std::multiset<std::string>({"B", "C"}));
}

TEST_CASE("Get Bought Contracts: selling one by one shrinks the listing to empty", "[broker][get_bought_contracts][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("A", 10, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 20, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 30, true), 0, 1).ok());

    // middle, first, last
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "B"), 0, 0, true).ok());
    CHECK(names_of(b, 0) == std::multiset<std::string>({"A", "C"}));
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "A"), 0, 0, true).ok());
    CHECK(names_of(b, 0) == std::multiset<std::string>({"C"}));
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "C"), 0, 0, true).ok());

    INFO("ERROR: Contracts remain listed after all were sold\n ERROR: Broker::get_bought_contracts");
    CHECK(b.get_bought_contracts(0).empty());
}

TEST_CASE("Get Bought Contracts: rebuy after sale lists every held contract once", "[broker][get_bought_contracts][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("A", 10, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 20, true), 0, 1).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "A"), 0, 0, true).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 30, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("D", 40, true), 0, 1).ok());

    INFO("ERROR: Listing after sell + rebuy is wrong\n ERROR: Broker::get_bought_contracts");
    CHECK(names_of(b, 0) == std::multiset<std::string>({"B", "C", "D"}));
}

// ============================================================================
// sell_contract   (id, cid, fee, selling_shares, sell_all)
// ============================================================================

TEST_CASE("Sell Contract: sell_all closes position and credits proceeds", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    // buy: 40 * 10 + 2 = 402  -> balance 99'598
    REQUIRE(b.buy_contract(0, make_contract("R", 40, true), 2, 10).ok());
    std::uint64_t const cid = cid_of(b, 0, "R");
    {
        absl::Status s = b.sell_contract(0, cid, 0, 0, true);
        CAPTURE(s.ToString(), cid);
        INFO("ERROR: sell_all on held contract should succeed\n ERROR: Broker::sell_contract");
        REQUIRE(s.ok());
    }

    // proceeds = 40 * 10 - 0 = 400  -> 99'998;  realized = (40 - 40) * 10 - 0 = 0
    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)));
    {
        INFO("ERROR: Balance should be 995.98 + 4.00 = 999.98 (proceeds subtracted instead of added?)\n ERROR: Broker::sell_contract");
        CHECK(b.available_balance(0) == 99'998);
    }
    {
        INFO("ERROR: Selling at the buy price with no fee should realize 0\n ERROR: Broker::sell_contract");
        CHECK(b.realized_pnl(0) == 0);
    }
    {
        INFO("ERROR: Closed position still listed\n ERROR: Broker::sell_contract");
        CHECK(b.get_bought_contracts(0).empty());
    }
}

TEST_CASE("Sell Contract: sell fee reduces proceeds and realized pnl", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("FEE", 40, true), 2, 10).ok());   // -> 99'598
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "FEE"), 3, 0, true).ok());

    // proceeds = 400 - 3 = 397 -> 99'995;  realized = 0 - 3 = -3
    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)));
    {
        INFO("ERROR: Balance should be 995.98 + 4.00 - 0.03 = 999.95\n ERROR: Broker::sell_contract");
        CHECK(b.available_balance(0) == 99'995);
    }
    {
        INFO("ERROR: Realized pnl should be -0.03 (fee only)\n ERROR: Broker::sell_contract");
        CHECK(b.realized_pnl(0) == -3);
    }
}

TEST_CASE("Sell Contract: partial sell keeps remaining shares", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("PART", 30, true), 0, 10).ok());   // -> 99'700
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "PART"), 0, 4, false).ok());

    // proceeds = 30 * 4 = 120 -> 99'820; realized 0
    auto const cv = find_named(b, 0, "PART");
    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)));
    {
        INFO("ERROR: Balance should be 997.00 + 1.20 = 998.20\n ERROR: Broker::sell_contract");
        CHECK(b.available_balance(0) == 99'820);
    }
    {
        INFO("ERROR: Partial sell at cost should realize 0 (price_bought not scaled by shares?)\n ERROR: Broker::sell_contract");
        CHECK(b.realized_pnl(0) == 0);
    }
    {
        INFO("ERROR: Remaining position wrong after partial sell\n ERROR: Broker::sell_contract");
        REQUIRE(cv.has_value());
        CHECK(cv->total_shares == 6);
    }
}

TEST_CASE("Sell Contract: selling exactly half does not close position", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("HALF", 30, true), 0, 10).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "HALF"), 0, 5, false).ok());

    auto const cv = find_named(b, 0, "HALF");
    INFO("ERROR: Position wiped when remaining shares == sold shares\n ERROR: Broker::sell_contract");
    REQUIRE(cv.has_value());
    CHECK(cv->total_shares == 5);
}

TEST_CASE("Sell Contract: selling every share without sell_all closes position", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("ALL", 30, true), 0, 10).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "ALL"), 0, 10, false).ok());

    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)));
    {
        INFO("ERROR: Zero-share position still listed\n ERROR: Broker::sell_contract");
        CHECK(b.get_bought_contracts(0).empty());
    }
    CHECK(b.available_balance(0) == 100'000);
    CHECK(b.realized_pnl(0) == 0);
}

TEST_CASE("Sell Contract: more shares than owned fails and leaves state untouched", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("OVER", 30, true), 1, 10).ok());
    std::uint64_t const cid    = cid_of(b, 0, "OVER");
    Snapshot const      before = snapshot(b, 0);
    {
        absl::Status s = b.sell_contract(0, cid, 0, 11, false);
        CAPTURE(s.ToString());
        INFO("ERROR: Selling more than owned should fail\n ERROR: Broker::sell_contract");
        CHECK_FALSE(s.ok());
        CHECK(s.code() == absl::StatusCode::kInvalidArgument);
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Sell Contract: already closed id fails", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("ONCE", 30, true), 1, 10).ok());
    std::uint64_t const cid = cid_of(b, 0, "ONCE");
    REQUIRE(b.sell_contract(0, cid, 0, 0, true).ok());

    Snapshot const before = snapshot(b, 0);
    {
        absl::Status s = b.sell_contract(0, cid, 0, 0, true);
        CAPTURE(s.ToString(), cid);
        INFO("ERROR: Selling a closed position should fail\n ERROR: Broker::sell_contract");
        CHECK_FALSE(s.ok());
    }
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Sell Contract: only the given id is affected", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("KEEP", 10, true),  1, 5).ok());
    REQUIRE(b.buy_contract(0, make_contract("SELL", 20, false), 1, 5).ok());
    auto const keep_before = find_named(b, 0, "KEEP");
    REQUIRE(keep_before.has_value());

    REQUIRE(b.sell_contract(0, cid_of(b, 0, "SELL"), 0, 0, true).ok());

    auto const v = b.get_bought_contracts(0);
    INFO("ERROR: Selling one cid affected another position\n ERROR: Broker::sell_contract");
    REQUIRE(v.size() == 1);
    require_variant_equal(*keep_before, v[0]);
}

TEST_CASE("Sell Contract: freed id never collides with a held contract", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("A", 10, true), 0, 1).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 20, true), 0, 1).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "A"), 0, 0, true).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 30, true), 0, 1).ok());

    std::uint64_t const id_b     = cid_of(b, 0, "B");
    std::uint64_t const id_c     = cid_of(b, 0, "C");
    auto const          b_before = find_named(b, 0, "B");
    CAPTURE(id_b, id_c);
    {
        INFO("ERROR: Recycled cid handed to a second live contract\n ERROR: model::Account::assign_cid");
        CHECK(id_b != id_c);
    }

    REQUIRE(b.sell_contract(0, id_c, 0, 0, true).ok());
    auto const b_after = find_named(b, 0, "B");
    INFO("ERROR: Selling C altered B\n ERROR: Broker::sell_contract");
    REQUIRE(b_after.has_value());
    require_variant_equal(*b_before, *b_after);
}

TEST_CASE("Sell Contract: partial sell does not free the cid", "[broker][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("PART", 30, true), 0, 10).ok());
    std::uint64_t const part_id = cid_of(b, 0, "PART");
    REQUIRE(b.sell_contract(0, part_id, 0, 5, false).ok());   // 5 of 10: the "== selling_shares" case
    auto const part_before = find_named(b, 0, "PART");

    REQUIRE(b.buy_contract(0, make_contract("NEW", 20, true), 0, 1).ok());
    std::uint64_t const new_id = cid_of(b, 0, "NEW");

    CAPTURE(part_id, new_id);
    INFO("ERROR: cid of a still-open position was recycled\n ERROR: Broker::sell_contract");
    REQUIRE(part_before.has_value());
    CHECK(new_id != part_id);
    auto const part_after = find_named(b, 0, "PART");
    REQUIRE(part_after.has_value());
    require_variant_equal(*part_before, *part_after);
}

// ============================================================================
// sell_all_same_contracts
// ============================================================================

TEST_CASE("Sell All Same: closes every contract with that name only", "[broker][sell_all_same]") {
    Broker b;
    setup_broker(b, 100'000);

    // OTHER: 25*4+1 = 101; SAME: 20*10+1 = 201, 65*10+1 = 651, 40*10+1 = 401
    REQUIRE(b.buy_contract(0, make_contract("OTHER", 25, true), 1, 4).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME",  20, true), 1, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME",  65, true), 1, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME",  40, true), 1, 10).ok());
    REQUIRE(b.available_balance(0) == 98'646);
    auto const other_before = find_named(b, 0, "OTHER");
    REQUIRE(other_before.has_value());

    {
        absl::Status s = b.sell_all_same_contracts(0, "SAME", 0);
        CAPTURE(s.ToString());
        INFO("ERROR: Selling all SAME should succeed (loop index passed as cid?)\n ERROR: Broker::sell_all_same_contracts");
        REQUIRE(s.ok());
    }

    // proceeds = 200 + 650 + 400 = 1'250 -> 99'896; realized 0 (sold at buy price, fee 0)
    auto const v = b.get_bought_contracts(0);
    CAPTURE(dollars(b.available_balance(0)), dollars(b.realized_pnl(0)), v.size());
    {
        INFO("ERROR: Wrong contracts closed\n ERROR: Broker::sell_all_same_contracts");
        REQUIRE(v.size() == 1);
        require_variant_equal(*other_before, v[0]);
    }
    {
        INFO("ERROR: Balance should be 986.46 + 12.50 = 998.96\n ERROR: Broker::sell_all_same_contracts");
        CHECK(b.available_balance(0) == 99'896);
    }
    CHECK(b.realized_pnl(0) == 0);
}

TEST_CASE("Sell All Same: accounts are isolated", "[broker][sell_all_same]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("SHARED", 30, true), 1, 10).ok());
    REQUIRE(b.buy_contract(1, make_contract("SHARED", 30, true), 1, 10).ok());
    Snapshot const before_1 = snapshot(b, 1);

    REQUIRE(b.sell_all_same_contracts(0, "SHARED", 0).ok());

    CHECK(b.get_bought_contracts(0).empty());
    require_unchanged(before_1, snapshot(b, 1));
}

// ============================================================================
// realized_pnl
// ============================================================================

TEST_CASE("Realized PnL: zero for new account", "[broker][realized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    CHECK(b.realized_pnl(0) == 0);
}

TEST_CASE("Realized PnL: unchanged by purchases", "[broker][realized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("P1", 40, true),  2, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("P2", 55, false), 1, 4).ok());

    CAPTURE(dollars(b.realized_pnl(0)));
    INFO("ERROR: Buying should not realize pnl\n ERROR: Broker::realized_pnl");
    CHECK(b.realized_pnl(0) == 0);
}

TEST_CASE("Realized PnL: accumulates across sales", "[broker][realized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("E1", 40, true),  2, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("E2", 60, false), 3, 5).ok());

    // sold at buy price, so realized = -sell fee:  -1, then -1 - 2 = -3
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "E1"), 1, 0, true).ok());
    std::int64_t const after_first = b.realized_pnl(0);
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "E2"), 2, 0, true).ok());
    std::int64_t const after_second = b.realized_pnl(0);

    CAPTURE(dollars(after_first), dollars(after_second));
    INFO("ERROR: Realized pnl should be -0.01 then -0.03\n ERROR: Broker::realized_pnl");
    CHECK(after_first == -1);
    CHECK(after_second == -3);
}

TEST_CASE("Realized PnL: unchanged by failed sell", "[broker][realized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("FAILSELL", 40, true), 2, 10).ok());
    REQUIRE_FALSE(b.sell_contract(0, cid_of(b, 0, "FAILSELL"), 0, 999, false).ok());
    CHECK(b.realized_pnl(0) == 0);
}

TEST_CASE("Realized PnL: accounts are isolated", "[broker][realized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());
    REQUIRE(b.buy_contract(0, make_contract("ISO", 40, true), 2, 10).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "ISO"), 5, 0, true).ok());

    INFO("ERROR: Account 1 realized pnl affected by account 0\n ERROR: Broker::realized_pnl");
    CHECK(b.realized_pnl(1) == 0);
}

// ============================================================================
// unrealized_pnl
// ============================================================================

TEST_CASE("Unrealized PnL: zero with no contracts", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    CHECK(b.unrealized_pnl(0) == 0);
}

TEST_CASE("Unrealized PnL: zero right after buying at market price", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("U1", 40, true),  2, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("U2", 60, false), 3, 5).ok());

    std::int64_t const upnl = b.unrealized_pnl(0);
    CAPTURE(dollars(upnl));
    INFO("ERROR: curr_price == price_bought, so upnl should be 0 (price_bought not multiplied by shares?)\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl == 0);
}

TEST_CASE("Unrealized PnL: equals sum of each ContractVariants::get_unrealized_pnl", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("P1", 40, true),  2, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("P2", 55, false), 1, 4).ok());
    REQUIRE(b.buy_contract(0, make_contract("P3", 15, true),  0, 20).ok());

    std::int64_t expected = 0;
    for (auto cv : b.get_bought_contracts(0)) expected += cv.get_unrealized_pnl();

    std::int64_t const upnl = b.unrealized_pnl(0);
    CAPTURE(dollars(upnl), dollars(expected));
    INFO("ERROR: upnl not equal to sum of contract upnl\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl == expected);
}

TEST_CASE("Unrealized PnL: consistent and non-mutating", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("REP", 25, true), 1, 8).ok());

    Snapshot const     before = snapshot(b, 0);
    std::int64_t const first  = b.unrealized_pnl(0);
    std::int64_t const second = b.unrealized_pnl(0);
    CHECK(first == second);
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Unrealized PnL: accounts are isolated", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());
    REQUIRE(b.buy_contract(0, make_contract("ISO", 50, true), 5, 10).ok());
    CHECK(b.unrealized_pnl(1) == 0);
}

TEST_CASE("Unrealized PnL: zero once all positions are closed", "[broker][unrealized_pnl][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("CLOSE", 40, true), 2, 10).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "CLOSE"), 0, 0, true).ok());

    CAPTURE(dollars(b.unrealized_pnl(0)));
    CHECK(b.unrealized_pnl(0) == 0);
}

// ============================================================================
// total_equity
// ============================================================================

TEST_CASE("Total Equity: no contracts equals balance", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);
    CHECK(b.total_equity(0) == b.available_balance(0));
    CHECK(b.total_equity(0) == 100'000);
}

TEST_CASE("Total Equity: equals balance + unrealized pnl after purchases", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    // E1: 40*10+2 = 402, E2: 60*5+3 = 303  -> balance 99'295, upnl 0
    REQUIRE(b.buy_contract(0, make_contract("E1", 40, true),  2, 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("E2", 60, false), 3, 5).ok());

    std::uint64_t const balance = b.available_balance(0);
    std::int64_t  const upnl    = b.unrealized_pnl(0);
    std::uint64_t const equity  = b.total_equity(0);
    CAPTURE(dollars(balance), dollars(upnl), dollars(equity));
    {
        INFO("ERROR: Balance should be 1,000.00 - 4.02 - 3.03 = 992.95\n ERROR: Broker::buy_contract");
        CHECK(balance == 99'295);
    }
    {
        INFO("ERROR: Equity should equal available_balance + unrealized_pnl\n ERROR: Broker::total_equity");
        CHECK(equity == balance + upnl);
    }
    {
        INFO("ERROR: Equity should be 992.95 (positions valued at their buy price)\n ERROR: Broker::total_equity");
        CHECK(equity == 99'295);
    }
}

TEST_CASE("Total Equity: consistent and non-mutating", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("REP", 20, true), 1, 3).ok());

    Snapshot const      before = snapshot(b, 0);
    std::uint64_t const first  = b.total_equity(0);
    std::uint64_t const second = b.total_equity(0);
    CHECK(first == second);
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Total Equity: unchanged by failed purchase", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    std::uint64_t const before = b.total_equity(0);
    REQUIRE_FALSE(b.buy_contract(0, make_contract("FAIL", 500'000, true), 0, 1).ok());
    std::uint64_t const after = b.total_equity(0);

    CAPTURE(dollars(before), dollars(after));
    CHECK(after == before);
}

TEST_CASE("Total Equity: accounts are isolated", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 30'000).ok());
    REQUIRE(b.buy_contract(0, make_contract("ISO", 50, true), 5, 10).ok());
    CHECK(b.total_equity(1) == 30'000);
}

TEST_CASE("Total Equity: equals balance once all positions are closed", "[broker][total_equity][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("CLOSE", 40, true), 2, 10).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "CLOSE"), 0, 0, true).ok());

    CAPTURE(dollars(b.total_equity(0)), dollars(b.available_balance(0)));
    INFO("ERROR: Equity after closing everything should be 1,000.00 - 0.02 buy fee = 999.98\n ERROR: Broker::total_equity");
    CHECK(b.total_equity(0) == b.available_balance(0));
    CHECK(b.total_equity(0) == 99'998);
}

// ============================================================================
// used_margin
// ============================================================================

TEST_CASE("Used Margin: zero for new account", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);
    CHECK(b.used_margin(0) == 0);
}

TEST_CASE("Used Margin: sum of curr_price * shares over open positions", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    // 40*100 = 4'000  +  70*50 = 3'500  -> 7'500 (fees excluded)
    REQUIRE(b.buy_contract(0, make_contract("M1", 40, true),  2, 100).ok());
    REQUIRE(b.buy_contract(0, make_contract("M2", 70, false), 5, 50).ok());

    std::uint32_t const m = b.used_margin(0);
    CAPTURE(dollars(m));
    INFO("ERROR: Used margin should be 40.00 + 35.00 = 75.00\n ERROR: Broker::used_margin");
    CHECK(m == 7'500);
}

TEST_CASE("Used Margin: reduced by a partial sell", "[broker][used_margin][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("M1", 40, true), 0, 100).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "M1"), 0, 30, false).ok());

    std::uint32_t const m = b.used_margin(0);
    CAPTURE(dollars(m));
    INFO("ERROR: Used margin should be 40 * 70 = 28.00\n ERROR: Broker::used_margin");
    CHECK(m == 2'800);
}

TEST_CASE("Used Margin: consistent and non-mutating", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("NOMUT", 25, true), 2, 40).ok());

    Snapshot const      before = snapshot(b, 0);
    std::uint32_t const first  = b.used_margin(0);
    std::uint32_t const second = b.used_margin(0);
    CHECK(first == second);
    require_unchanged(before, snapshot(b, 0));
}

TEST_CASE("Used Margin: unchanged by failed purchase", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("OK", 30, true), 1, 50).ok());
    std::uint32_t const before = b.used_margin(0);

    REQUIRE_FALSE(b.buy_contract(0, make_contract("FAIL", 999'900, true), 0, 1).ok());
    CHECK(b.used_margin(0) == before);
}

TEST_CASE("Used Margin: accounts are isolated", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());
    REQUIRE(b.buy_contract(0, make_contract("ISO", 60, true), 5, 500).ok());
    CHECK(b.used_margin(1) == 0);
}

TEST_CASE("Used Margin: zero once all positions are closed", "[broker][used_margin][sell_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.buy_contract(0, make_contract("M1", 40, true),  2, 100).ok());
    REQUIRE(b.buy_contract(0, make_contract("M2", 70, false), 5, 50).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "M1"), 0, 0, true).ok());
    REQUIRE(b.sell_contract(0, cid_of(b, 0, "M2"), 0, 0, true).ok());

    CAPTURE(dollars(b.used_margin(0)));
    CHECK(b.used_margin(0) == 0);
}

// ============================================================================
// ContractVariants methods (struct only, no Broker)
// ============================================================================

TEST_CASE("ContractVariants::get_unrealized_pnl: zero at buy price for many shares", "[contract_variants][unrealized_pnl]") {
    ContractVariants cv{};
    cv.price_bought = 40;
    cv.curr_price   = 40;
    cv.total_shares = 10;

    CAPTURE(dollars(cv.get_unrealized_pnl()));
    INFO("ERROR: (40 - 40) * 10 should be 0; price_bought is per contract, not total\n ERROR: ContractVariants::get_unrealized_pnl");
    CHECK(cv.get_unrealized_pnl() == 0);
}

TEST_CASE("ContractVariants::get_unrealized_pnl: price rise is a profit", "[contract_variants][unrealized_pnl]") {
    ContractVariants cv{};
    cv.price_bought = 40;
    cv.curr_price   = 50;
    cv.total_shares = 10;

    CAPTURE(dollars(cv.get_unrealized_pnl()));
    INFO("ERROR: (50 - 40) * 10 should be 1.00\n ERROR: ContractVariants::get_unrealized_pnl");
    CHECK(cv.get_unrealized_pnl() == 100);
}

TEST_CASE("ContractVariants::get_unrealized_pnl: price fall is a loss", "[contract_variants][unrealized_pnl]") {
    ContractVariants cv{};
    cv.price_bought = 40;
    cv.curr_price   = 35;
    cv.total_shares = 10;

    CAPTURE(dollars(cv.get_unrealized_pnl()));
    INFO("ERROR: (35 - 40) * 10 should be -0.50\n ERROR: ContractVariants::get_unrealized_pnl");
    CHECK(cv.get_unrealized_pnl() == -50);
}

TEST_CASE("ContractVariants::get_unrealized_pnl: single share", "[contract_variants][unrealized_pnl]") {
    ContractVariants cv{};
    cv.price_bought = 40;
    cv.curr_price   = 50;
    cv.total_shares = 1;
    CHECK(cv.get_unrealized_pnl() == 10);
}

TEST_CASE("ContractVariants::get_unrealized_pnl: empty variant is zero", "[contract_variants][unrealized_pnl]") {
    ContractVariants cv{};
    CHECK(cv.get_unrealized_pnl() == 0);
}

TEST_CASE("ContractVariants::sell_cost: curr_price * shares", "[contract_variants][sell_cost]") {
    ContractVariants cv{};
    cv.price_bought = 10;
    cv.curr_price   = 37;
    cv.total_shares = 50;

    INFO("ERROR: sell_cost should use curr_price and the given share count\n ERROR: ContractVariants::sell_cost");
    CHECK(cv.sell_cost(4) == 148);
    CHECK(cv.sell_cost(50) == 1'850);
    CHECK(cv.sell_cost(0) == 0);
}