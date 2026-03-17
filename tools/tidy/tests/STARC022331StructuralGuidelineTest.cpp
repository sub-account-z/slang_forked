// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022331StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022331StructuralGuideline", R"(
module top;
  logic clk_i, clk_b_i, d, q;
  always @(posedge clk_i or posedge clk_b_i)
    q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022331StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022331StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i)
    q <= d;
endmodule
)");
    CHECK(result);
}
