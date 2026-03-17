// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021432StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021432StructuralGuideline", R"(
module top(input logic clk_i);
  logic d1, d2, q1, q2;
  always_ff @(posedge clk_i) q1 <= d1;
  always_ff @(posedge q1) q2 <= d2;  // FF output used as clock
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021432StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021432StructuralGuideline", R"(
module top(input logic clk_i);
  logic d1, d2, q1, q2;
  always_ff @(posedge clk_i) q1 <= d1;
  always_ff @(posedge clk_i) q2 <= d2;
endmodule
)");
    CHECK(result);
}
