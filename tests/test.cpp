#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"

#include <iostream>

TEST_CASE("Test", "[example]") {
    std::cout << "Testing" << std::endl;
}