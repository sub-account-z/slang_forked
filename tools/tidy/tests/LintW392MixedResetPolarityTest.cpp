// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW392MixedResetPolarity: violation case 1") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module test3( Q1, Q2, DataIn, C_SCLK1, C_SRST1 );
input [2:0] DataIn;
input C_SCLK1;
input  C_SRST1;
output [2:0]  Q1, Q2;
reg clk;
reg [2:0] Q1,Q2,Q3;
always @( posedge C_SCLK1 or posedge  C_SRST1 )
begin
if (C_SRST1) //VIOLATION
  Q1 = 2'b11;
else
  Q1 = DataIn[1:0];
end
always @( posedge C_SCLK1 or negedge C_SRST1 )begin
if (!C_SRST1)
  Q2 = 2'b11;
else
  Q2 = DataIn[1:0];
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW392MixedResetPolarity: violation case 2") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module test (y1, y2, data1, data2, enable, preset, clear);
  input data1, data2, enable, preset, clear;
  output y1, y2;
  reg y1, y2;

  always @(enable or clear or preset or data1)
    begin: forset1_PROC
    if (clear)
      y1 = 0;
    else
      if (preset) //high active "preset"
        y1 = 1;
      else
        if (enable)
          y1 = data1;
    end

  always @(enable or clear or preset or data2)
    begin: forset2_PROC
    if (clear)
      y2 = 0;
    else
if (!preset) //low active "preset"
      y2 = 1;
      else
        if (enable)
          y2 = data2;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW392MixedResetPolarity: pass case 1") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW392MixedResetPolarity: pass case 2") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb unique case (sel) 1'b0: y = a; 1'b1: y = b; endcase
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW392MixedResetPolarity: pass case 3") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module top_a(
  input logic clk,
  input logic rst,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or posedge rst)
    if (rst)
      q <= '0;
    else
      q <= d;
endmodule

module top_b(
  input logic clk,
  input logic rst,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge rst)
    if (!rst)
      q <= '0;
    else
      q <= d;
endmodule
)");
  CHECK(result);
}

TEST_CASE("LintW392MixedResetPolarity: pass case 4") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module top(input logic clk, input logic rst, input logic d, output logic q);
  // Historical note only:
  // if (rst) q <= '0;
  // if (!rst) q <= '0;
  always_ff @(posedge clk or posedge rst)
    if (rst)
      q <= '0;
    else
      q <= d;
endmodule
)");
  CHECK(result);
}

TEST_CASE("LintW392MixedResetPolarity: pass case 5") {
  auto result = runCheckTest("LintW392MixedResetPolarity", R"(
module top(input logic clk, input logic rst, input logic en, input logic d, output logic q);
  always_ff @(posedge clk or posedge rst)
    if (rst)
      q <= '0;
    else begin
      if (en)
        q <= d;
      else if (!en)
        q <= '0;
    end
endmodule
)");
  CHECK(result);
}
