// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW66StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW66StructuralGuideline", R"(
module mod(i1, en, o1);
  input i1, en;
  output o1;
  reg o1;

  always@(en or i1)
repeat(en)
      o1 = i1;

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW66StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW66StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW66StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW66StructuralGuideline", R"(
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
