// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021614StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021614StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  // Clock generation logic mixed with data
  logic clk_gen;
  assign clk_gen = ~clk_i;
  always_ff @(posedge clk_gen) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021614StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021614StructuralGuideline", R"(
module clk_gen(input logic clk_i, output logic clk_o);
  assign clk_o = clk_i;
endmodule
)");
    CHECK(result);
}
