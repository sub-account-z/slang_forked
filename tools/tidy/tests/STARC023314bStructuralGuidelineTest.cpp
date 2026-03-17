// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC023314bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC023314bStructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  // FF without async set or reset
  always_ff @(posedge clk_i)
    q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC023314bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC023314bStructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK(result);
}
