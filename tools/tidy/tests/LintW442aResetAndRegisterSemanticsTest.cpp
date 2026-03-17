// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442aResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("LintW442aResetAndRegisterSemantics", R"(
module dut(D, clk, R, Q);
  output Q;
  input D, clk, R;
  reg Q;
  always @(posedge clk or posedge R)
    begin
      Q = D;
      if(R) Q = 0;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442aResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW442aResetAndRegisterSemantics", R"(
module DFF(D, clk, R, Q);
  output Q;
  input D, clk, R;
  reg Q;

  reg d1, d2;
  always@(posedge clk or posedge R)
    begin
      d2 = d1;
      if(R) Q = 0;
      else Q = D;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442aResetAndRegisterSemantics: violation case 3") {
        auto result = runCheckTest("LintW442aResetAndRegisterSemantics", R"(
module dut(input logic D, input logic clk, input logic R, output logic Q);
    always_ff @(posedge clk or posedge R)
        begin
            Q <= D;
            if (R) Q <= 1'b0;
        end
endmodule
)");
        CHECK_FALSE(result);
}

TEST_CASE("LintW442aResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW442aResetAndRegisterSemantics", R"(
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

TEST_CASE("LintW442aResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("LintW442aResetAndRegisterSemantics", R"(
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
