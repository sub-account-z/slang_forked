// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW339aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW339aStructuralGuideline", R"(
module top;
    logic a, b, y;
    assign y = (a === b);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW339aStructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW339aStructuralGuideline", R"(
module MEM(clk, address, enable, data);
  input [7:0] data;
  input enable, clk;
  output [7:0] address;

  reg [7:0] address;

  always @(posedge clk)
    begin
      if (enable === 1)
        address <= data;
      else
        address <= 8'h00;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW339aStructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW339aStructuralGuideline", R"(
module test(in1, in2, clk, out1);
  input [1:0] in1, in2;
  input clk;
  output [1:0]out1;

  reg [1:0]out1;

  wire [1:0] count;

  assign count = (in1 !== 1'b1)? 2'b10 : 2'b01;

  always @(posedge clk)
    begin
      out1 <= (in2 !== count) ? in1 : in2;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW339aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW339aStructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW339aStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW339aStructuralGuideline", R"(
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
