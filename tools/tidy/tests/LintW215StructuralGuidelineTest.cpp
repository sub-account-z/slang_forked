// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW215StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW215StructuralGuideline", R"(
module W215_mod2(in1, sel, out1);
  input in1, sel;
  output out1;
  reg out1;

  integer i;
  initial
    i = 10;

  always@(in1 or sel)
    if(sel == 1'b1)
      out1 <= in1;
    else
out1 <= i[0];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW215StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW215StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW215StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW215StructuralGuideline", R"(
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
