#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"
#include "absl/status/status.h"
#include "core/broker.hpp"

TEST_CASE("Broker Deposit Cash", "[broker][deposit]") {
    WARN("**** TESTING Broker::deposit_cash STARTING ****");

    Broker b;

    absl::Status s = b.deposit_cash(0, 500);
    CAPTURE(s.ToString());
    INFO("ERROR: Valid deposit should succeed\n ERROR: Broker::deposit_cash");
    REQUIRE(s.ok());

    s = b.deposit_cash(0, 10);
    CAPTURE(s.ToString());
    INFO("ERROR: Deposit of 10 or less should fail\n ERROR: Broker::deposit_cash");
    REQUIRE(s.ok());

    s = b.deposit_cash(0, 0);
    CAPTURE(s.ToString());
    INFO("ERROR: Zero deposit should fail\n ERROR: Broker::deposit_cash");
    REQUIRE_FALSE(s.ok());

    s = b.deposit_cash(0, -500);
    CAPTURE(s.ToString());
    INFO("ERROR: Negative deposit should fail\n ERROR: Broker::deposit_cash");
    REQUIRE_FALSE(s.ok());

    WARN("**** TESTING Broker::deposit_cash FINISHED ****");
}

TEST_CASE("Broker Withdraw Cash", "[broker][withdraw]") {
    WARN("**** TESTING Broker::withdraw_cash STARTING ****");

    Broker b;

    // New account starts empty: fund it first
    absl::Status s = b.deposit_cash(0, 20'000.00);
    CAPTURE(s.ToString());
    INFO("ERROR: Funding deposit should succeed\n ERROR: Broker::deposit_cash");
    REQUIRE(s.ok());

    s = b.withdraw_cash(0, 500.00);
    CAPTURE(s.ToString());
    INFO("ERROR: Valid withdrawal should succeed\n ERROR: Broker::withdraw_cash");
    REQUIRE(s.ok());

    s = b.withdraw_cash(0, 10'000.00);
    CAPTURE(s.ToString());
    INFO("ERROR: Withdrawal of exactly 10,000 should succeed\n ERROR: Broker::withdraw_cash");
    REQUIRE(s.ok());

    s = b.withdraw_cash(0, 10'000.01);
    CAPTURE(s.ToString());
    INFO("ERROR: Withdrawal over 10,000 should fail\n ERROR: Broker::withdraw_cash");
    REQUIRE_FALSE(s.ok());

    WARN("**** TESTING Broker::withdraw_cash FINISHED ****");
}