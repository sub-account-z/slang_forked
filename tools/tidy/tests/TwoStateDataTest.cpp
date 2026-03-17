// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("TwoStateData: bit signals are rejected") {
    auto result = runCheckTest("TwoStateData", R"(
module top;
    bit ready;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("TwoStateData: int signals are rejected") {
    auto result = runCheckTest("TwoStateData", R"(
module top;
    int count;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("TwoStateData: logic signals are accepted") {
    auto result = runCheckTest("TwoStateData", R"(
module top;
    logic ready;
    logic [3:0] state;
endmodule
)");
    CHECK(result);
}