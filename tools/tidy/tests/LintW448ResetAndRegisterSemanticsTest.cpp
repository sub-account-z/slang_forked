// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW448ResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("LintW448ResetAndRegisterSemantics", R"(
module test(in, out1, out2, clk, rst);
  input in;
  input clk, rst;
  output out1, out2;
  reg out1, out2;
  always @(posedge clk or posedge rst)
  begin
    if(rst) out1 <= 0;
    else out1 <= in;
  end
  always@(posedge clk)
  begin
    if(rst) out2 <= 0;
    else out2 <= in;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW448ResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW448ResetAndRegisterSemantics", R"(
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

TEST_CASE("LintW448ResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("LintW448ResetAndRegisterSemantics", R"(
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

TEST_CASE("LintW448ResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW448ResetAndRegisterSemantics", R"(
module top(
    input logic clk,
    input logic rst,
    input logic d,
    output logic q1,
    output logic q2
);
    always @(posedge rst or posedge clk)
        if (rst)
            q1 <= '0;
        else
            q1 <= d;

    always @(posedge clk)
        if (rst)
            q2 <= '0;
        else
            q2 <= d;
endmodule
)");
    CHECK_FALSE(result);
}
