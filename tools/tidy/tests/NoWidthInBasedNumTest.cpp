// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoWidthInBasedNum: violation case 1") {
    auto result = runCheckTest("NoWidthInBasedNum", R"(
module top;
  logic [7:0] data;
  assign data = 'hFF;  // no width in based number
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoWidthInBasedNum: pass case 1") {
    auto result = runCheckTest("NoWidthInBasedNum", R"(
module top;
  logic [7:0] data;
  assign data = 8'hFF;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NoWidthInBasedNum: pass case 2") {
    auto result = runCheckTest("NoWidthInBasedNum", R"(
module top;
  logic [7:0] data;
  assign data = 42;
endmodule
)");
    CHECK(result);
}
