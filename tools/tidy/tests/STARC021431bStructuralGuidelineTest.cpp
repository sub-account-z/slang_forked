// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021431bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021431bStructuralGuideline", R"(
module top(input logic clk_i);
  logic q1, q2, d;
  always_ff @(posedge clk_i) q1 <= d;
  always_ff @(negedge clk_i) q2 <= d;  // both edges in same module
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021431bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021431bStructuralGuideline", R"(
module top(input logic clk_i);
  logic q, d;
  always_ff @(posedge clk_i) q <= d;
endmodule
)");
    CHECK(result);
}
