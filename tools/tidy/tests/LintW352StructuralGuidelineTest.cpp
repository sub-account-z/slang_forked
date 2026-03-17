// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW352StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW352StructuralGuideline", R"(
module mod(out, in, clk, reset);

  output [3:0] out;
  input [3:0] in;
  input clk;
  input reset;
  reg [3:0] out;
  integer i;

  always @ (posedge clk or negedge reset)
    for (i = 0; 4; i = i + 1)      
if ( !reset )
        out[i] = 1'b0;
      else
        out[i] = in[i];

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW352StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW352StructuralGuideline", R"(
module W352_mod1(in1, in2, out1);
  input [5:0] in1, in2;
  output [5:0] out1;
  reg [5:0] out1;
  integer i;
  always @(in1 or in2)
    for (i = 0; i <= 5; i = i + 1)
      out1[i] = in1[i] | in2[i];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW352StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW352StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW352StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW352StructuralGuideline", R"(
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
