// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW391ClockingSignalSemantics: violation case 1") {
    auto result = runCheckTest("LintW391ClockingSignalSemantics", R"(
module test (out1, out2, in1, in2, clk);
  input  in1, in2, clk;
  output out1, out2;

  reg out1, out2;

  always @(posedge clk)
    out1 = in1;

  always @(negedge clk)
    out2 = in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW391ClockingSignalSemantics: pass case 1") {
    auto result = runCheckTest("LintW391ClockingSignalSemantics", R"(
module top (
    input logic clk_i,
    input logic rst_ni
);
    logic d;
    logic q;
    always_ff @(posedge clk_i or negedge rst_ni) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW391ClockingSignalSemantics: pass case 2") {
    auto result = runCheckTest("LintW391ClockingSignalSemantics", R"(
module top ;
    logic clk_a;
    logic clk_b;
    logic d1;
    logic d2;
    logic q1;
    logic q2;
    always @(posedge clk_a) q1 = d1;
    always @(negedge clk_b) q2 = d2;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW391ClockingSignalSemantics: pass case 3") {
    auto result = runCheckTest("LintW391ClockingSignalSemantics", R"(
module top (
    input logic clk,
    input logic rst
);
    logic d1;
    logic d2;
    logic q1;
    logic q2;
    always_ff @(posedge clk or posedge rst)
        if (rst)
            q1 <= '0;
        else
            q1 <= d1;
    always_ff @(posedge clk or negedge rst)
        if (!rst)
            q2 <= '0;
        else
            q2 <= d2;
endmodule
)");
    CHECK(result);
}
