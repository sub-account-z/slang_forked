// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW122CombinationalSensitivityList: violation case 1") {
    auto result = runCheckTest("LintW122CombinationalSensitivityList", R"SV(
module mod_not_in_sens (input in1, input in2, output reg out1);
  always @(in1) begin
    out1 = in1 & in2;
  end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW122CombinationalSensitivityList: violation case 2") {
    auto result = runCheckTest("LintW122CombinationalSensitivityList", R"SV(
module chip (
  input wire [7:0] a, b,
  input wire [15:0] max_prod,
  input wire [8:0] max_sum,
  input wire error,
  output logic [8:0] sum_out,
  output logic [15:0] mult_out
);

  function automatic [8:0] mult(input [7:0] m, input [7:0] n);
    mult = 0;
    if (!error)
      mult = m * n;
    if (mult > max_prod)
      mult = max_prod;
  endfunction

  task automatic sum(input [7:0] p, input [7:0] q, output [8:0] sum_result);
    sum_result = 0;
    if (!error)
      sum_result = p + q;
    if (sum_result > max_sum)
      sum_result = max_sum;
  endtask

  always @* begin
    sum(a, b, sum_out);
    mult_out = mult(a, b);
  end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW122CombinationalSensitivityList: pass case 1") {
    auto result = runCheckTest("LintW122CombinationalSensitivityList", R"SV(
module mod_ok (input in1, input in2, output reg out1);
  always @(in1 or in2) begin
    out1 = in1 & in2;
  end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW122CombinationalSensitivityList: pass case 2") {
    auto result = runCheckTest("LintW122CombinationalSensitivityList", R"SV(
module test (input clk, input in, input in1, output reg out);
  always @(posedge clk) begin
    out <= in ^ in1;
  end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW122CombinationalSensitivityList: pass case 3") {
    auto result = runCheckTest("LintW122CombinationalSensitivityList", R"SV(
module test(input logic clk, input logic rst_n, input logic d, output logic q);
  always @(posedge clk or negedge rst_n) begin
    if (!rst_n)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)SV");
    CHECK(result);
}
