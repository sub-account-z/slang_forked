// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021316StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021316StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;  // async reset
    else if (!rst_ni) q <= 1'b0;  // same signal as sync reset
    else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021316StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021316StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK(result);
}
