// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022332StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022332StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  // both edges of same clock in always block
  always @(posedge clk_i or negedge clk_i)
    q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022332StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022332StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i)
    q <= d;
endmodule
)");
    CHECK(result);
}
