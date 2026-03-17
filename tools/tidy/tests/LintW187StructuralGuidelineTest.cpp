// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW187StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW187StructuralGuideline", R"(
module test;
  reg [1:0] addr_int, data_out, data_in;
  reg clk, clk1;
  reg [1:0]sel;
  reg [3:0] a_1, b_1;

  always @(posedge clk or posedge clk1)
    case (sel)
      default : data_out <= 2'bx;
      0       : data_out <= data_in;
      1       : data_out <= data_in;
      2       : if (a_1 == b_1) data_out <= data_in;
      3       : if (a_1 != b_1) data_out <= 2'b11;
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW187StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW187StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW187StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW187StructuralGuideline", R"(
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
