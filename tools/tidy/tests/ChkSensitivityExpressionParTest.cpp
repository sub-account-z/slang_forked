// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ChkSensitivityExpressionPar: violation case 1") {
    auto result = runCheckTest("ChkSensitivityExpressionPar", R"(
module test(in, clk, reset, out);
  input in, clk, reset;
  output out;

  reg out;

  always @ (posedge(clk) or negedge(reset))
    out = in;

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ChkSensitivityExpressionPar: pass case 1") {
    auto result = runCheckTest("ChkSensitivityExpressionPar", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ChkSensitivityExpressionPar: pass case 2") {
    auto result = runCheckTest("ChkSensitivityExpressionPar", R"(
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
