// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442cResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("LintW442cResetAndRegisterSemantics", R"(
module dut(clk, reset, q);
  output q;
  input clk, reset;
  reg q, d;
  always @(posedge reset or negedge clk)
    begin
      if (&reset)
        q = 0;
      else
        q = d;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442cResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW442cResetAndRegisterSemantics", R"(
module test(reset,q);
output q;
input reset;
reg q,clk,d;

always @(posedge reset or negedge clk)
  begin
    if (&reset)  
    q = 0;
    else
      q = d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442cResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW442cResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset
);
    logic d;
    logic q;
    assign actual_reset = &reset;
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

TEST_CASE("LintW442cResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("LintW442cResetAndRegisterSemantics", R"(
module dut(input logic clk, input logic reset, input logic d, output logic q);
  always_ff @(posedge reset or negedge clk)
    begin
      if (&reset)
        q <= 1'b0;
      else
        q <= d;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442cResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("LintW442cResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset,
    input logic d,
    output logic q
);
    logic actual_reset;
    assign actual_reset = &reset;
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
