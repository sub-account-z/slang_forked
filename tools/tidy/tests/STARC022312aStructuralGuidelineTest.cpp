// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022312aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022312aStructuralGuideline", R"(
module top(input logic clk_i);
  reg q;
  always @(posedge clk_i)
    assign q = 1'b1;  // quasi-continuous assignment
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022312aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022312aStructuralGuideline", R"(
module top(input logic clk_i);
  logic q;
  always_ff @(posedge clk_i)
    q <= 1'b1;
endmodule
)");
    CHECK(result);
}
