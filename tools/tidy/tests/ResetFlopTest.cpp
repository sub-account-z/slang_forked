// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ResetFlop: violation case 1") {
    auto result = runCheckTest("ResetFlop", R"(
module case1(clock, srst, din);
input clock;
input srst;
input [7:0] din;
reg [7:0] qOut;
always@(posedge clock)
  if(!srst)
  begin
    qOut[1] = 0;
    qOut[2] = din[2];
  end
  else
  begin
    qOut[1] = din[1];
    qOut[2] = 0;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ResetFlop: violation case 2") {
    auto result = runCheckTest("ResetFlop", R"(
module top(
    input logic clk,
    input logic reset,
    input logic d,
    output logic q
);
always @(posedge clk)
  if (reset)
    q <= 1'b0;
  else
    q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ResetFlop: pass case 1") {
    auto result = runCheckTest("ResetFlop", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ResetFlop: pass case 2") {
    auto result = runCheckTest("ResetFlop", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
