#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"
#include "absl/status/status.h"
#include "core/broker.hpp"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

// TESTS CREATED BY CLAUDE BUT REVIEWED BY HUMAN
// All money values are in CENTS (e.g. 99'295 == $992.95).

namespace {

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

Contract make_contract(std::string const& name, std::uint64_t price, std::uint32_t fee, bool pos) {
    Contract c;
    c.name       = name;
    c.curr_price = price;
    c.fee        = fee;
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

void require_contract_equal(Contract const& before, Contract const& after) {
    INFO("ERROR: Contract was altered\n ERROR: struct Contract");
    CHECK(before.time_obtained == after.time_obtained);
    CHECK(before.name == after.name);
    CHECK(before.fee == after.fee);
    CHECK(before.curr_price == after.curr_price);
    CHECK(before.pos == after.pos);
}

void require_variant_equal(ContractVariants const& a, ContractVariants const& b) {
    INFO("ERROR: ContractVariants data inconsistent between calls\n ERROR: struct ContractVariants");
    CHECK(a.time_bought == b.time_bought);
    CHECK(a.pos == b.pos);
    CHECK(a.name == b.name);
    CHECK(a.price_bought == b.price_bought);
    CHECK(a.curr_price == b.curr_price);
    CHECK(a.fee == b.fee);
    CHECK(a.total_cost == b.total_cost);
    CHECK(a.total_shares == b.total_shares);
}

void require_variant_matches_contract(ContractVariants const& cv, Contract const& c, std::uint32_t shares) {
    std::uint64_t const expected_cost = c.curr_price * shares + c.fee;
    CAPTURE(cv.name, c.name, cv.total_shares, shares,
            dollars(cv.price_bought), dollars(cv.curr_price), dollars(c.curr_price),
            dollars(cv.fee), dollars(c.fee),
            dollars(cv.total_cost), dollars(expected_cost));
    INFO("ERROR: ContractVariants not initialized from Contract\n ERROR: Broker::construct_contract");
    CHECK(cv.name == c.name);
    CHECK(cv.pos == c.pos);
    CHECK(cv.price_bought == c.curr_price);
    CHECK(cv.curr_price == static_cast<std::int64_t>(c.curr_price));
    CHECK(cv.fee == c.fee);
    CHECK(cv.total_shares == shares);
    CHECK(cv.total_cost == expected_cost);
    CHECK(cv.time_bought >= c.time_obtained);
}

} // namespace

// ============================================================================
// deposit_cash / withdraw_cash
// ============================================================================

TEST_CASE("Broker Deposit Cash", "[broker][deposit]") {
    WARN("**** TESTING Broker::deposit_cash STARTING ****");

    Broker b;
    {
        absl::Status s = b.add_account("account_0", 0);   // id 0
        CAPTURE(s.ToString());
        INFO("ERROR: Adding account 0 should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }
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
        absl::Status s = b.deposit_cash(0, -500);
        CAPTURE(s.ToString());
        INFO("ERROR: Negative deposit should fail\n ERROR: Broker::deposit_cash");
       CHECK_FALSE(s.ok());
    }

    WARN("**** TESTING Broker::deposit_cash FINISHED ****");
}

TEST_CASE("Broker Withdraw Cash", "[broker][withdraw]") {
    WARN("**** TESTING Broker::withdraw_cash STARTING ****");

    Broker b;
    {
        absl::Status s = b.add_account("account_0", 0);   // id 0
        CAPTURE(s.ToString());
        INFO("ERROR: Adding account 0 should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }
    {
        absl::Status s = b.deposit_cash(0, 20'000);
        CAPTURE(s.ToString());
        INFO("ERROR: Funding deposit should succeed\n ERROR: Broker::deposit_cash");
        REQUIRE(s.ok());
    }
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

    WARN("**** TESTING Broker::withdraw_cash FINISHED ****");
}

// ============================================================================
// buy_contract
// ============================================================================

TEST_CASE("Buy Contract: valid purchase deducts total cost", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);   // $1,000.00

    // cost = 45 * 10 + 2 = 452  ($4.52)
    Contract c = make_contract("AAPL_YES", 45, 2, true);
    {
        absl::Status s = b.buy_contract(0, c, 10);
        CAPTURE(s.ToString());
        INFO("ERROR: Valid purchase should succeed\n ERROR: Broker::buy_contract");
        REQUIRE(s.ok());
    }

    std::uint64_t const balance  = b.available_balance(0);
    std::uint64_t const expected = 100'000 - 452;   // 99'548 ($995.48)
    CAPTURE(dollars(balance), dollars(expected));
    {
        INFO("ERROR: Balance not reduced by total_cost\n ERROR: Broker::buy_contract");
        CHECK(balance == expected);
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
    REQUIRE(b.buy_contract(0, make_contract("A", 30, 1, true),  5).ok());
    REQUIRE(b.buy_contract(0, make_contract("B", 70, 3, false), 3).ok());
    REQUIRE(b.buy_contract(0, make_contract("C", 10, 0, true),  100).ok());

    std::uint64_t const balance  = b.available_balance(0);
    std::uint64_t const expected = 100'000 - 1'364;   // 98'636 ($986.36)
    CAPTURE(dollars(balance), dollars(expected));
    {
        INFO("ERROR: Balance inconsistent after multiple purchases\n ERROR: Broker::buy_contract");
        CHECK(balance == expected);
    }
    {
        INFO("ERROR: Not all purchases stored\n ERROR: Broker::buy_contract");
        CHECK(b.get_bought_contracts(0).size() == 3);
    }
}

TEST_CASE("Buy Contract: insufficient balance fails and leaves state untouched", "[broker][buy_contract]") {
    Broker empty;
    {
        absl::Status s = empty.add_account("empty_account", 0);   // id 0
        CAPTURE(s.ToString());
        INFO("ERROR: Adding empty account should succeed\n ERROR: Broker::add_account");
        REQUIRE(s.ok());
    }

    {
        absl::Status s = empty.buy_contract(0, make_contract("BROKE", 50, 1, true), 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase with zero balance should fail\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
        CHECK(s.code() == absl::StatusCode::kInvalidArgument);
    }
    {
        CAPTURE(dollars(empty.available_balance(0)));
        INFO("ERROR: Failed purchase altered balance\n ERROR: Broker::buy_contract");
        CHECK(empty.available_balance(0) == 0);
    }
    {
        INFO("ERROR: Failed purchase stored a contract\n ERROR: Broker::buy_contract");
        CHECK(empty.get_bought_contracts(0).empty());
    }
}

TEST_CASE("Buy Contract: price above balance fails", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    {
        absl::Status s = b.buy_contract(0, make_contract("EXPENSIVE", 100'001, 0, true), 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase above balance should fail\n ERROR: Broker::buy_contract");
        CHECK_FALSE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)));
    INFO("ERROR: Failed purchase changed state\n ERROR: Broker::buy_contract");
    CHECK(b.available_balance(0) == 100'000);
    CHECK(b.get_bought_contracts(0).empty());
}

TEST_CASE("Buy Contract: price exactly equal to balance succeeds", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);

    {
        absl::Status s = b.buy_contract(0, make_contract("EXACT", 100'000, 0, true), 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase equal to balance should succeed\n ERROR: Broker::buy_contract");
        REQUIRE(s.ok());
    }

    CAPTURE(dollars(b.available_balance(0)));
    CHECK(b.available_balance(0) == 0);
    CHECK(b.get_bought_contracts(0).size() == 1);
}

TEST_CASE("Buy Contract: purchases are isolated per account", "[broker][buy_contract]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 50'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("ISO", 25, 1, false), 4).ok());

    CAPTURE(dollars(b.available_balance(1)));
    INFO("ERROR: Purchase on account 0 affected account 1\n ERROR: Broker::buy_contract");
    CHECK(b.get_bought_contracts(1).empty());
    CHECK(b.available_balance(1) == 50'000);
}

// ============================================================================
// struct Contract is never altered
// ============================================================================

TEST_CASE("Contract: unchanged after successful purchase", "[broker][contract][immutability]") {
    Broker b;
    setup_broker(b, 100'000);

    Contract       c    = make_contract("IMMUTABLE", 60, 5, true);
    Contract const copy = c;

    REQUIRE(b.buy_contract(0, c, 7).ok());
    require_contract_equal(copy, c);
}

TEST_CASE("Contract: unchanged after failed purchase", "[broker][contract][immutability]") {
    Broker b;
    setup_broker(b, 100'000);

    Contract       big  = make_contract("BIG", 500'000, 100, false);
    Contract const copy = big;

    REQUIRE_FALSE(b.buy_contract(0, big, 1).ok());
    require_contract_equal(copy, big);
}

TEST_CASE("Contract: unchanged after repeated purchases", "[broker][contract][immutability]") {
    Broker b;
    setup_broker(b, 100'000);

    Contract       c    = make_contract("IMMUTABLE", 60, 5, true);
    Contract const copy = c;

    for (int i = 0; i < 5; ++i) {
        CAPTURE(i);
        REQUIRE(b.buy_contract(0, c, 2).ok());
    }
    require_contract_equal(copy, c);
}

TEST_CASE("Contract: unchanged after every query function", "[broker][contract][immutability]") {
    Broker b;
    setup_broker(b, 100'000);

    Contract       c    = make_contract("IMMUTABLE", 60, 5, true);
    Contract const copy = c;

    REQUIRE(b.buy_contract(0, c, 3).ok());

    (void)b.used_margin(0);
    (void)b.unrealized_pnl(0);
    (void)b.total_equity(0);
    (void)b.get_bought_contracts(0);
    (void)b.available_balance(0);

    require_contract_equal(copy, c);
}

// ============================================================================
// ContractVariants construction
// ============================================================================

TEST_CASE("ContractVariants: fields copied from Contract", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract          c      = make_contract("CV_YES", 42, 3, true);
    std::time_t const before = std::time(nullptr);

    REQUIRE(b.buy_contract(0, c, 25).ok());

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

    Contract c = make_contract("CV_NO", 58, 1, false);
    REQUIRE(b.buy_contract(0, c, 9).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    require_variant_matches_contract(v[0], c, 9);
    CHECK(v[0].pos == false);
}

TEST_CASE("ContractVariants: zero fee", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract c = make_contract("NOFEE", 33, 0, true);
    REQUIRE(b.buy_contract(0, c, 3).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    require_variant_matches_contract(v[0], c, 3);

    CAPTURE(dollars(v[0].total_cost));
    CHECK(v[0].total_cost == 99);   // $0.99
}

TEST_CASE("ContractVariants: single share", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract c = make_contract("ONE", 75, 2, true);
    REQUIRE(b.buy_contract(0, c, 1).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    require_variant_matches_contract(v[0], c, 1);

    CAPTURE(dollars(v[0].total_cost));
    CHECK(v[0].total_cost == 77);   // $0.77
}

TEST_CASE("ContractVariants: each variant matches its own Contract", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    Contract c1 = make_contract("FIRST",  10, 1, true);
    Contract c2 = make_contract("SECOND", 20, 2, false);
    Contract c3 = make_contract("THIRD",  30, 3, true);

    REQUIRE(b.buy_contract(0, c1, 10).ok());
    REQUIRE(b.buy_contract(0, c2, 20).ok());
    REQUIRE(b.buy_contract(0, c3, 30).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 3);
    require_variant_matches_contract(v[0], c1, 10);
    require_variant_matches_contract(v[1], c2, 20);
    require_variant_matches_contract(v[2], c3, 30);
}

TEST_CASE("ContractVariants: curr_price is per variant, not shared", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    REQUIRE(b.buy_contract(0, make_contract("SAME", 20, 1, true), 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME", 65, 1, true), 10).ok());
    REQUIRE(b.buy_contract(0, make_contract("SAME", 40, 1, true), 10).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 3);

    CAPTURE(dollars(v[0].curr_price), dollars(v[1].curr_price), dollars(v[2].curr_price));
    INFO("ERROR: curr_price not independent per ContractVariants\n ERROR: struct ContractVariants");
    CHECK(v[0].curr_price == 20);
    CHECK(v[1].curr_price == 65);
    CHECK(v[2].curr_price == 40);
}

TEST_CASE("ContractVariants: curr_price is per contract, not multiplied by shares", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    REQUIRE(b.buy_contract(0, make_contract("PER_SHARE", 37, 2, false), 50).ok());

    auto const v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);

    CAPTURE(dollars(v[0].curr_price), v[0].total_shares);
    INFO("ERROR: curr_price should be per contract, not total\n ERROR: struct ContractVariants");
    CHECK(v[0].curr_price == 37);
    CHECK(v[0].curr_price != 37 * 50);
}

TEST_CASE("ContractVariants: curr_price stable across repeated calls", "[broker][contract_variants]") {
    Broker b;
    setup_broker(b, 200'000);

    REQUIRE(b.buy_contract(0, make_contract("STABLE_CP", 55, 1, true), 6).ok());

    (void)b.used_margin(0);
    (void)b.unrealized_pnl(0);
    (void)b.total_equity(0);

    auto const v1 = b.get_bought_contracts(0);
    auto const v2 = b.get_bought_contracts(0);
    REQUIRE(v1.size() == 1);
    REQUIRE(v2.size() == 1);

    CAPTURE(dollars(v1[0].curr_price), dollars(v2[0].curr_price));
    INFO("ERROR: curr_price changed between calls\n ERROR: struct ContractVariants");
    CHECK(v1[0].curr_price == 55);
    CHECK(v1[0].curr_price == v2[0].curr_price);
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
        Contract c = make_contract(names[i], 10 * (i + 1), 1, i % 2 == 0);
        CAPTURE(i, names[i]);
        REQUIRE(b.buy_contract(0, c, static_cast<std::uint32_t>(i + 1)).ok());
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

    REQUIRE(b.buy_contract(0, make_contract("X", 40, 2, true),  5).ok());
    REQUIRE(b.buy_contract(0, make_contract("Y", 60, 1, false), 8).ok());

    auto const v1 = b.get_bought_contracts(0);
    auto const v2 = b.get_bought_contracts(0);

    REQUIRE(v1.size() == v2.size());
    for (std::size_t i = 0; i < v1.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(v1[i], v2[i]);
    }
}

TEST_CASE("Get Bought Contracts: returned vector is a copy", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("ORIG", 50, 2, true), 4).ok());

    auto v = b.get_bought_contracts(0);
    REQUIRE(v.size() == 1);
    v[0].name         = "TAMPERED";
    v[0].total_shares = 999;
    v[0].curr_price   = 12'345;
    v.clear();

    auto const fresh = b.get_bought_contracts(0);
    INFO("ERROR: Returned vector aliases internal state\n ERROR: Broker::get_bought_contracts");
    REQUIRE(fresh.size() == 1);
    CAPTURE(fresh[0].name, fresh[0].total_shares, dollars(fresh[0].curr_price));
    CHECK(fresh[0].name == "ORIG");
    CHECK(fresh[0].total_shares == 4);
    CHECK(fresh[0].curr_price == 50);
}

TEST_CASE("Get Bought Contracts: data stable across other query calls", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("STABLE", 35, 3, true), 6).ok());
    auto const before = b.get_bought_contracts(0);

    (void)b.used_margin(0);
    (void)b.unrealized_pnl(0);
    (void)b.total_equity(0);
    (void)b.available_balance(0);

    auto const after = b.get_bought_contracts(0);
    REQUIRE(before.size() == after.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before[i], after[i]);
    }
}

TEST_CASE("Get Bought Contracts: failed purchase does not change contracts", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("KEEP", 20, 1, true), 2).ok());
    auto const before = b.get_bought_contracts(0);

    REQUIRE_FALSE(b.buy_contract(0, make_contract("FAIL", 1'000'000, 0, true), 1).ok());

    auto const after = b.get_bought_contracts(0);
    REQUIRE(before.size() == after.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before[i], after[i]);
    }
}

TEST_CASE("Get Bought Contracts: accounts are isolated", "[broker][get_bought_contracts]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("ACC0",   10, 1, true),  1).ok());
    REQUIRE(b.buy_contract(1, make_contract("ACC1_A", 20, 1, false), 2).ok());
    REQUIRE(b.buy_contract(1, make_contract("ACC1_B", 30, 1, true),  3).ok());

    auto const v0 = b.get_bought_contracts(0);
    auto const v1 = b.get_bought_contracts(1);

    REQUIRE(v0.size() == 1);
    REQUIRE(v1.size() == 2);
    CHECK(v0[0].name == "ACC0");
    CHECK(v1[0].name == "ACC1_A");
    CHECK(v1[1].name == "ACC1_B");
}

// ============================================================================
// unrealized_pnl
// ============================================================================

TEST_CASE("Unrealized PnL: zero with no contracts", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);

    std::int64_t const upnl = b.unrealized_pnl(0);
    CAPTURE(dollars(upnl));
    INFO("ERROR: Empty portfolio should have zero upnl\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl == 0);
}

TEST_CASE("Unrealized PnL: equals sum of each ContractVariants::unrealized_pnl", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("P1", 40, 2, true),  10).ok());
    REQUIRE(b.buy_contract(0, make_contract("P2", 55, 1, false), 4).ok());
    REQUIRE(b.buy_contract(0, make_contract("P3", 15, 0, true),  20).ok());

    auto v = b.get_bought_contracts(0);
    std::int64_t expected = 0;
    for (auto& cv : v) {
        expected += cv.get_unrealized_pnl();
    }

    std::int64_t const upnl = b.unrealized_pnl(0);
    CAPTURE(dollars(upnl), dollars(expected));
    INFO("ERROR: upnl not equal to sum of contract upnl\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl == expected);
}

TEST_CASE("Unrealized PnL: matches total_cost - curr_price * total_shares", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);

    // total_cost = 40 * 10 + 2 = 402, curr_price * shares = 400  ->  upnl = 2
    REQUIRE(b.buy_contract(0, make_contract("R", 40, 2, true), 10).ok());

    std::int64_t const upnl     = b.unrealized_pnl(0);
    std::int64_t const expected = 402 - 40 * 10;
    CAPTURE(dollars(upnl), dollars(expected));
    INFO("ERROR: upnl should be total_cost - curr_price * total_shares\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl == expected);
}

TEST_CASE("Unrealized PnL: consistent across repeated calls", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("REP", 25, 1, true), 8).ok());

    std::int64_t const first  = b.unrealized_pnl(0);
    std::int64_t const second = b.unrealized_pnl(0);
    std::int64_t const third  = b.unrealized_pnl(0);

    CAPTURE(dollars(first), dollars(second), dollars(third));
    INFO("ERROR: upnl changed between calls\n ERROR: Broker::unrealized_pnl");
    CHECK(first == second);
    CHECK(second == third);
}

TEST_CASE("Unrealized PnL: does not mutate balance or contracts", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("NOMUT", 30, 2, false), 5).ok());

    std::uint64_t const bal_before = b.available_balance(0);
    auto const          before     = b.get_bought_contracts(0);

    (void)b.unrealized_pnl(0);

    std::uint64_t const bal_after = b.available_balance(0);
    auto const          after     = b.get_bought_contracts(0);

    CAPTURE(dollars(bal_before), dollars(bal_after));
    CHECK(bal_before == bal_after);
    REQUIRE(before.size() == after.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before[i], after[i]);
    }
}

TEST_CASE("Unrealized PnL: accounts are isolated", "[broker][unrealized_pnl]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("ISO", 50, 5, true), 10).ok());

    std::int64_t const upnl_1 = b.unrealized_pnl(1);
    CAPTURE(dollars(upnl_1));
    INFO("ERROR: Account 1 upnl affected by account 0\n ERROR: Broker::unrealized_pnl");
    CHECK(upnl_1 == 0);
}

// ============================================================================
// total_equity
// ============================================================================

TEST_CASE("Total Equity: no contracts equals balance", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    std::uint64_t const equity  = b.total_equity(0);
    std::uint64_t const balance = b.available_balance(0);
    CAPTURE(dollars(equity), dollars(balance));

    {
        INFO("ERROR: Equity should equal balance with no positions\n ERROR: Broker::total_equity");
        CHECK(equity == balance);
    }
    {
        INFO("ERROR: Equity should equal the $1,000.00 deposited\n ERROR: Broker::total_equity");
        CHECK(equity == 100'000);
    }
}

TEST_CASE("Total Equity: equals balance + unrealized pnl after purchases", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    // E1: total_cost = 40 * 10 + 2 = 402, upnl = 402 - 400 = 2
    // E2: total_cost = 60 * 5  + 3 = 303, upnl = 303 - 300 = 3
    REQUIRE(b.buy_contract(0, make_contract("E1", 40, 2, true),  10).ok());
    REQUIRE(b.buy_contract(0, make_contract("E2", 60, 3, false), 5).ok());

    std::uint64_t const balance  = b.available_balance(0);
    std::int64_t  const upnl     = b.unrealized_pnl(0);
    std::uint64_t const equity   = b.total_equity(0);
    std::uint64_t const expected = balance + upnl;
    CAPTURE(dollars(balance), dollars(upnl), dollars(equity), dollars(expected));

    {
        INFO("ERROR: Balance should be 1,000.00 - 4.02 - 3.03 = 992.95\n ERROR: Broker::buy_contract");
        CHECK(balance == 99'295);
    }
    {
        INFO("ERROR: Unrealized pnl should be 0.02 + 0.03 = 0.05\n ERROR: Broker::unrealized_pnl");
        CHECK(upnl == 5);
    }
    {
        INFO("ERROR: Equity should equal available_balance + unrealized_pnl\n ERROR: Broker::total_equity");
        CHECK(equity == expected);
    }
    {
        INFO("ERROR: Equity should be 992.95 + 0.05 = 993.00\n ERROR: Broker::total_equity");
        CHECK(equity == 99'300);
    }
}

TEST_CASE("Total Equity: consistent across repeated calls", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("REP", 20, 1, true), 3).ok());

    std::uint64_t const first  = b.total_equity(0);
    std::uint64_t const second = b.total_equity(0);
    std::uint64_t const third  = b.total_equity(0);
    CAPTURE(dollars(first), dollars(second), dollars(third));

    INFO("ERROR: Equity changed between calls\n ERROR: Broker::total_equity");
    CHECK(first == second);
    CHECK(second == third);
}

TEST_CASE("Total Equity: does not mutate balance or contracts", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("NOMUT", 30, 2, true), 4).ok());

    std::uint64_t const bal_before = b.available_balance(0);
    auto const          before     = b.get_bought_contracts(0);

    (void)b.total_equity(0);

    std::uint64_t const bal_after = b.available_balance(0);
    auto const          after     = b.get_bought_contracts(0);

    CAPTURE(dollars(bal_before), dollars(bal_after));
    {
        INFO("ERROR: total_equity changed available_balance\n ERROR: Broker::total_equity");
        CHECK(bal_before == bal_after);
    }
    {
        INFO("ERROR: total_equity changed number of contracts\n ERROR: Broker::total_equity");
        REQUIRE(before.size() == after.size());
    }
    for (std::size_t i = 0; i < before.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before[i], after[i]);
    }
}

TEST_CASE("Total Equity: unchanged by failed purchase", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);

    std::uint64_t const before = b.total_equity(0);
    {
        absl::Status s = b.buy_contract(0, make_contract("FAIL", 500'000, 0, true), 1);
        CAPTURE(s.ToString());
        INFO("ERROR: Purchase above balance should fail\n ERROR: Broker::buy_contract");
        REQUIRE_FALSE(s.ok());
    }
    std::uint64_t const after = b.total_equity(0);

    CAPTURE(dollars(before), dollars(after));
    INFO("ERROR: Failed purchase changed equity\n ERROR: Broker::total_equity");
    CHECK(after == before);
}

TEST_CASE("Total Equity: accounts are isolated", "[broker][total_equity]") {
    Broker b;
    setup_broker(b, 100'000);
    {
        absl::Status s = b.deposit_cash(1, 30'000);
        CAPTURE(s.ToString());
        INFO("ERROR: Funding account 1 should succeed\n ERROR: Broker::deposit_cash");
        REQUIRE(s.ok());
    }

    REQUIRE(b.buy_contract(0, make_contract("ISO", 50, 5, true), 10).ok());

    std::uint64_t const equity_1 = b.total_equity(1);
    CAPTURE(dollars(equity_1));
    INFO("ERROR: Account 1 equity affected by account 0 purchase\n ERROR: Broker::total_equity");
    CHECK(equity_1 == 30'000);
}

// ============================================================================
// used_margin
// ============================================================================

TEST_CASE("Used Margin: zero for new account", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    std::uint32_t const m = b.used_margin(0);
    CAPTURE(dollars(m));
    INFO("ERROR: New account should have zero used margin\n ERROR: Broker::used_margin");
    CHECK(m == 0);
}

TEST_CASE("Used Margin: consistent across repeated calls after purchase", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("M1", 40, 2, true), 100).ok());

    std::uint32_t const first  = b.used_margin(0);
    std::uint32_t const second = b.used_margin(0);
    std::uint32_t const third  = b.used_margin(0);

    CAPTURE(dollars(first), dollars(second), dollars(third));
    INFO("ERROR: Used margin changed between calls (dirty flag handling)\n ERROR: Broker::used_margin");
    CHECK(first == second);
    CHECK(second == third);
}

TEST_CASE("Used Margin: non-decreasing as contracts are added", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    std::uint32_t const m0 = b.used_margin(0);

    REQUIRE(b.buy_contract(0, make_contract("M1", 50, 5, true), 200).ok());
    std::uint32_t const m1 = b.used_margin(0);

    REQUIRE(b.buy_contract(0, make_contract("M2", 70, 5, false), 300).ok());
    std::uint32_t const m2 = b.used_margin(0);

    CAPTURE(dollars(m0), dollars(m1), dollars(m2));
    INFO("ERROR: Used margin decreased after purchase\n ERROR: Broker::used_margin");
    CHECK(m1 >= m0);
    CHECK(m2 >= m1);
}

TEST_CASE("Used Margin: unchanged by failed purchase", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("OK", 30, 1, true), 50).ok());
    std::uint32_t const before = b.used_margin(0);

    REQUIRE_FALSE(b.buy_contract(0, make_contract("FAIL", 999'900, 0, true), 1).ok());
    std::uint32_t const after = b.used_margin(0);

    CAPTURE(dollars(before), dollars(after));
    INFO("ERROR: Failed purchase changed used margin\n ERROR: Broker::used_margin");
    CHECK(after == before);
}

TEST_CASE("Used Margin: does not mutate balance or contracts", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);

    REQUIRE(b.buy_contract(0, make_contract("NOMUT", 25, 2, true), 40).ok());

    std::uint64_t const bal_before = b.available_balance(0);
    auto const          before     = b.get_bought_contracts(0);

    (void)b.used_margin(0);

    std::uint64_t const bal_after = b.available_balance(0);
    auto const          after     = b.get_bought_contracts(0);

    CAPTURE(dollars(bal_before), dollars(bal_after));
    CHECK(bal_before == bal_after);
    REQUIRE(before.size() == after.size());
    for (std::size_t i = 0; i < before.size(); ++i) {
        CAPTURE(i);
        require_variant_equal(before[i], after[i]);
    }
}

TEST_CASE("Used Margin: accounts are isolated", "[broker][used_margin]") {
    Broker b;
    setup_broker(b, 100'000);
    REQUIRE(b.deposit_cash(1, 100'000).ok());

    REQUIRE(b.buy_contract(0, make_contract("ISO", 60, 5, true), 500).ok());

    std::uint32_t const m1 = b.used_margin(1);
    CAPTURE(dollars(m1));
    INFO("ERROR: Account 1 margin affected by account 0\n ERROR: Broker::used_margin");
    CHECK(m1 == 0);
}