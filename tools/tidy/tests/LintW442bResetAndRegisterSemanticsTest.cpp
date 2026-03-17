// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442bResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module dut(in1, clk, reset, out1);
  input in1;
  input clk, reset;
  output out1;
  reg out1;
  always @(posedge clk or posedge reset)
    begin
      if(reset == out1)
        out1 <= 1'b0;
      else
        out1 <= in1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module mod(in1, clk, reset, set, out1);
  input [1:0] in1;
  input clk, reset, set;
  output [1:0] out1;
  reg [1:0] out1;

  always @(posedge clk or posedge reset)
    begin
if(reset == !set) 
       out1 <= 2'b00;
      else
        out1 <= in1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset
);
    logic b;
    logic d;
    logic q;
    always @(posedge reset or negedge clk)
     begin
        if (reset != b)   
       q = 1'b0;
        else
          q = d;
     end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset
);
    logic b;
    logic d;
    logic q;
    assign actual_reset = (reset != b);
      always @(posedge actual_reset or negedge clk)
       begin
        if (actual_reset)
          q = 1'b0;
        else
          q = d;
       end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW442bResetAndRegisterSemantics: violation case 4") {
  auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module top (
  input logic clk,
  input logic reset,
  input logic b,
  input logic d,
  output logic q
);
  always_ff @(posedge reset or negedge clk)
   begin
    if (reset != b)
      q <= 1'b0;
    else
      q <= d;
   end
endmodule
)");
  CHECK_FALSE(result);
}

TEST_CASE("LintW442bResetAndRegisterSemantics: pass case 2") {
  auto result = runCheckTest("LintW442bResetAndRegisterSemantics", R"(
module top (
  input logic clk,
  input logic reset,
  input logic b,
  input logic d,
  output logic q
);
  logic actual_reset;
  assign actual_reset = (reset != b);
  always_ff @(posedge actual_reset or negedge clk)
     begin
    if (actual_reset)
      q <= 1'b0;
    else
      q <= d;
     end
endmodule
)");
  CHECK(result);
}
