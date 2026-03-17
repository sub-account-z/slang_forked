// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW424StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW424StructuralGuideline", R"(
module func(in1, out1, out2, rst, clk);
  input clk, rst;
  input [3:0] in1;
  output [31:0] out1, out2;

  reg [31:0] out1, out2;
  integer g1;

  always @(in1 or rst)
    if (rst)
      out1 = 1;
    else
      out1 = factorial(in1);

  always @(posedge clk)
    out2 <= out1;

  function [31:0] factorial;
    input [3:0] operand;
    reg [4:0] index;
    begin
      factorial = operand ? 1 : 0;
      g1 = 1;
      for (index=2; index<=15; index=index+1)
        begin
          if (index <= operand)
            factorial = index * factorial;
        end
    end
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW424StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW424StructuralGuideline", R"(
module top(input logic [3:0] a, output logic [3:0] y);
  function automatic [3:0] clamp_value(input logic [3:0] in);
    begin
      y = in;
      clamp_value = in;
    end
  endfunction

  always_comb y = clamp_value(a);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW424StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW424StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW424StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW424StructuralGuideline", R"(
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
