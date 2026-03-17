// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("BitTypeSignalUsage: violation case 1") {
    auto result = runCheckTest("BitTypeSignalUsage", R"(
module top;
    bit ready;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BitTypeSignalUsage: pass case 1") {
    auto result = runCheckTest("BitTypeSignalUsage", R"(
module top ;
    logic ready;
endmodule
)");
    CHECK(result);
}

TEST_CASE("BitTypeSignalUsage: pass case 2") {
    auto result = runCheckTest("BitTypeSignalUsage", R"(
module top ;
    logic [3:0] state;
endmodule
)");
    CHECK(result);
}
