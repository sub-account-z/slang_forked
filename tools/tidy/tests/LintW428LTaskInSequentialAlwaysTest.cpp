// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW428LTaskInSequentialAlways: violation case 1") {
    auto result = runCheckTest("LintW428LTaskInSequentialAlways", R"SV(
module top(input logic clk, input logic d, output logic q);
  always @(posedge clk) begin
    q <= d;
    t1;
  end

  task t1;
    q <= 1'b0;
  endtask
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW428LTaskInSequentialAlways: violation case 2") {
    auto result = runCheckTest("LintW428LTaskInSequentialAlways", R"SV(
module top(input logic clk, input logic d, output logic q);
  always_ff @(posedge clk) begin
    q <= d;
    t1;
  end

  task t1;
    q <= 1'b0;
  endtask
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW428LTaskInSequentialAlways: pass case 1") {
    auto result = runCheckTest("LintW428LTaskInSequentialAlways", R"SV(
module top(input logic enable, input logic data, output logic q);
  always @(enable or data) begin
    q = data;
    t1;
  end

  task t1;
    q = 1'b0;
  endtask
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW428LTaskInSequentialAlways: pass case 2") {
    auto result = runCheckTest("LintW428LTaskInSequentialAlways", R"SV(
module top(input logic clk, input logic d, output logic q);
  always @(posedge clk) begin
    q <= d;
  end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW428LTaskInSequentialAlways: pass case 3") {
    auto result = runCheckTest("LintW428LTaskInSequentialAlways", R"SV(
module top(input logic clk, input logic d, output logic q);
  always_ff @(posedge clk) begin
    q <= d;
  end
endmodule
)SV");
    CHECK(result);
}
