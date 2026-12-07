#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"
#include "core/portfolio.hpp"

TEST_CASE("Portfolio Initialization Default Constructor", "[portfolio]") {
    WARN("**** TESTING Portfolio Initialization STARTING ****");

    Portfolio p1;

    double cb   = p1.get_cash_balance();
    double ab   = p1.get_available_balance();
    double um   = p1.get_used_margin();
    double te   = p1.get_total_equity();
    double upnl = p1.get_unrealized_pnl();
    double rpnl = p1.get_realized_pnl();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 100'000.00);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 100'000.00);
    
    CAPTURE(um);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_used_margin");
    REQUIRE(um == 0.00);

    CAPTURE(te);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_total_equity");
    REQUIRE(te == 100'000.00);

    CAPTURE(upnl);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_unrealized_pnl");
    REQUIRE(upnl == 0.00);

    CAPTURE(rpnl);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_realized_pnl");
    REQUIRE(rpnl == 0.00);

    WARN("**** TESTING Portfolio Initialization FINISHED ****");
}

TEST_CASE("Portfolio Initialization With Cash", "[portfolio]") {
    WARN("**** TESTING Portfolio Initialization With Cash STARTING ****");

    Portfolio p1(50'000.456);

    double cb   = p1.get_cash_balance();
    double ab   = p1.get_available_balance();
    double um   = p1.get_used_margin();
    double te   = p1.get_total_equity();
    double upnl = p1.get_unrealized_pnl();
    double rpnl = p1.get_realized_pnl();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 50'000.45);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 50'000.45);

    CAPTURE(um);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_used_margin");
    REQUIRE(um == 0.00);

    CAPTURE(te);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_total_equity");
    REQUIRE(te == 50'000.45);

    CAPTURE(upnl);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_unrealized_pnl");
    REQUIRE(upnl == 0.00);

    CAPTURE(rpnl);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_realized_pnl");
    REQUIRE(rpnl == 0.00);

    // ---- Tiny amount: floors to zero ----
    Portfolio p2(0.004);

    cb = p2.get_cash_balance();
    ab = p2.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 0.00);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 0.00);

    // ---- Single digits: floors ----
    Portfolio p3(1.234);

    cb = p3.get_cash_balance();
    ab = p3.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 1.23);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 1.23);

    // ---- Tens: one decimal place, no change ----
    Portfolio p4(75.5);

    cb = p4.get_cash_balance();
    ab = p4.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 75.50);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 75.50);

    // ---- Hundreds: floors, no carry ----
    Portfolio p5(999.999);

    cb = p5.get_cash_balance();
    ab = p5.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 999.99);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 999.99);

    // ---- Ten thousands: floors ----
    Portfolio p6(12'345.678);

    cb = p6.get_cash_balance();
    ab = p6.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 12'345.67);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 12'345.67);

    // ---- Millions: floors ----
    Portfolio p7(1'234'567.891);

    cb = p7.get_cash_balance();
    ab = p7.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 1'234'567.89);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 1'234'567.89);

    // ---- Hundreds of millions: floors ----
    Portfolio p8(987'654'321.129);

    cb = p8.get_cash_balance();
    ab = p8.get_available_balance();

    CAPTURE(cb);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_cash_balance");
    REQUIRE(cb == 987'654'321.12);

    CAPTURE(ab);
    INFO("ERROR: Porfolio is not initialized correctly\n ERROR: Portfolio::get_available_balance");
    REQUIRE(ab == 987'654'321.12);

    WARN("**** TESTING Portfolio Initialization With Cash FINISHED ****");
}