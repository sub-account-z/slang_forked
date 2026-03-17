// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LowToHighPackedRange: ascending packed ranges are rejected") {
    auto result = runCheckTest("LowToHighPackedRange", R"(
module top;
    logic [0:7] data;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LowToHighPackedRange: ascending packed net ranges are rejected") {
    auto result = runCheckTest("LowToHighPackedRange", R"(
module top;
    wire [0:31] addr;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LowToHighPackedRange: descending packed ranges are accepted") {
    auto result = runCheckTest("LowToHighPackedRange", R"(
module top;
    logic [7:0] data;
    wire [31:0] addr;
endmodule
)");
    CHECK(result);
}