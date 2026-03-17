// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW427StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW427StructuralGuideline", R"(
module test(in, out, clk);
  input [3:0] in;
  input clk;
  output [3:0] out;

  reg [3:0] out, a, b, c;

  always @(posedge clk)
    begin
      a = in - 1;
      proc_a(a, c);
      out = a;
    end

  task proc_a;
    input [3:0] a;
    output [3:0] c;
    reg [3:0] c;

    begin
      b = a + 1;
      if (a==0)
        disable proc_a;
      c = b + 2;
    end
  endtask
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW427StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW427StructuralGuideline", R"(
module top;
  logic b;
  logic y;

  task automatic t1(output logic o);
    o = b;
  endtask

  initial t1(y);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW427StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW427StructuralGuideline", R"(
module top(input logic a, output logic y);
  logic global_state;

  task automatic t1(output logic o);
    o = a ^ global_state;
  endtask

  always_comb t1(y);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW427StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW427StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW427StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW427StructuralGuideline", R"(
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
