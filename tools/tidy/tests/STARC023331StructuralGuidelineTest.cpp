// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC023331StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC023331StructuralGuideline", R"(
module top(input logic clk_i);
  logic q;
  // clock connected to D input of FF
  always_ff @(posedge clk_i)
    q <= clk_i;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC023331StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC023331StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i)
    q <= d;
endmodule
)");
    CHECK(result);
}
