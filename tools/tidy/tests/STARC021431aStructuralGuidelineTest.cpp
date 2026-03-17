// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021431aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021431aStructuralGuideline", R"(
module top(input logic clk_i);
  logic en, d, q;
  wire gated_clk = clk_i & en;  // gated clock
  always_ff @(posedge gated_clk)
    q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021431aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021431aStructuralGuideline", R"(
module top(input logic clk_i);
  logic en, d, q;
  always_ff @(posedge clk_i)
    if (en) q <= d;
endmodule
)");
    CHECK(result);
}
