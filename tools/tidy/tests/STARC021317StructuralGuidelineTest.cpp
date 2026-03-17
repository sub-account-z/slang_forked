// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021317StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021317StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic set_n, d, q;
  // FF with both async set and async reset
  always_ff @(posedge clk_i or negedge rst_ni or negedge set_n)
    if (!rst_ni) q <= 1'b0;
    else if (!set_n) q <= 1'b1;
    else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021317StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021317StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK(result);
}
