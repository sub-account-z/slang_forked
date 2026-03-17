// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW289StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW289StructuralGuideline", R"(
module mod(i1, i2, clk, res, o1);
  input  i1, i2;
  input clk, res;
  output  o1;
  reg o1;

  real a, b;

  always @(posedge clk or negedge res)
    if (a!=b)   
   o1 <= a + b;
    else
      o1 = a-b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW289StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW289StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW289StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW289StructuralGuideline", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic y;
    child u0(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
