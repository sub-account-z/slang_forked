// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW295StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW295StructuralGuideline", R"(
module test (clk1, in, cntr, out);
  input clk1, in;
  input [1:0] cntr;
  output out;

  event test;
  reg a_1, a_2;

  always @(clk1 or test)
    a_2 = in;

  always @(test)
    a_1 <= in;

  assign out = a_1 + a_2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW295StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW295StructuralGuideline", R"(
module test(in1, out1);
  input in1;
  event in2;
  output out1;

  reg out1;

  always @(in1)
    begin
      #10 out1 = in1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW295StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW295StructuralGuideline", R"(
module test(in1, out1);
  input in1;
  event in2;
  output out1;

  reg out1;

  always @(in1)
    begin
      #10 out1 = in1;
      ->in2;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW295StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW295StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW295StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW295StructuralGuideline", R"(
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
