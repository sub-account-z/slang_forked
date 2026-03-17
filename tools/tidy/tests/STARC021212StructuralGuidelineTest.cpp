// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021212StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021212StructuralGuideline", R"(
module top;
  logic a, b, q;
  // RS latch using primitives
  nand g1(q, a, b);
  nand g2(b, q, a);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021212StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021212StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021212StructuralGuideline: pass case 2") {
    auto result = runCheckTest("STARC021212StructuralGuideline", R"(
module top;
  logic a, b, c, q0, q1;
  nand g1(q0, a, b);
  nand g2(q1, b, c);
endmodule
)");
    CHECK(result);
}
