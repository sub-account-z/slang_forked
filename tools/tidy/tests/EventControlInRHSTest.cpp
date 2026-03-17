// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("EventControlInRHS: violation case 1") {
    auto result = runCheckTest("EventControlInRHS", R"(
module top(input logic clk_i);
  logic a, y;
  always @(posedge clk_i)
    y = @(posedge clk_i) a;  // event control in RHS
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EventControlInRHS: pass case 1") {
    auto result = runCheckTest("EventControlInRHS", R"(
module top(input logic clk_i);
  logic a, y;
  always @(posedge clk_i)
    y <= a;
endmodule
)");
    CHECK(result);
}
