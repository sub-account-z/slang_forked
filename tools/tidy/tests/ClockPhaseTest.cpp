// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ClockPhase: violation case 1") {
    auto result = runCheckTest("ClockPhase", R"(
module test(clock, in1, in2, out1, out2);
  input  clock;
  input  [63:0] in1, in2;
  output [63:0] out1, out2;
  reg    [63:0] out1, out2;

always@(posedge clock)
   out1 = in1;

always@(negedge clock)
   out2 = in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ClockPhase: pass case 1") {
    auto result = runCheckTest("ClockPhase", R"(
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

TEST_CASE("ClockPhase: pass case 2") {
    auto result = runCheckTest("ClockPhase", R"(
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
