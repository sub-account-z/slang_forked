// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW449LLatchEnableExpression: violation case 1") {
  auto result = runCheckTest("LintW449LLatchEnableExpression", R"(
module top (enable, rst, data, out);
  input  enable, rst, data;
  output out;

  reg temp, q;

  always @(enable or rst or data)
    if (rst)
      temp <= 1'b0;
    else if (enable)
       temp <= data;

  always @(enable or rst or temp)
    if (rst)
      q <= 1'b0;
    else if (~enable)
      q <= temp;

  assign out = q;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW449LLatchEnableExpression: pass case 1") {
  auto result = runCheckTest("LintW449LLatchEnableExpression", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW449LLatchEnableExpression: pass case 2") {
  auto result = runCheckTest("LintW449LLatchEnableExpression", R"(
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

TEST_CASE("LintW449LLatchEnableExpression: violation case 2") {
  auto result = runCheckTest("LintW449LLatchEnableExpression", R"(
module top;
  logic rst;
  logic en;
  logic d;
  logic q;
  always_latch begin
    if (rst)
      q <= 1'b0;
    else if (~en)
      q <= d;
  end
endmodule
)");
  CHECK_FALSE(result);
}

TEST_CASE("LintW449LLatchEnableExpression: pass case 3") {
  auto result = runCheckTest("LintW449LLatchEnableExpression", R"(
module top;
  logic en;
  logic d;
  logic q;
  always_latch begin
    if (en)
      q <= d;
  end
endmodule
)");
  CHECK(result);
}
