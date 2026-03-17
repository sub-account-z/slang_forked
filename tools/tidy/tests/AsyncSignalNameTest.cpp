// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("AsyncSignalName: violation case 1") {
    auto result = runCheckTest("AsyncSignalName", R"(
module top(
  input logic clk,
  input logic rst,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge rst) begin
    if (!rst)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AsyncSignalName: violation case 2") {
    auto result = runCheckTest("AsyncSignalName", R"(
module top(
  input logic clk_i,
  input logic reset_n,
  input logic d_i,
  output logic q_o
);
  always_ff @(posedge clk_i or negedge reset_n) begin
    if (!reset_n)
      q_o <= 1'b0;
    else
      q_o <= d_i;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AsyncSignalName: pass case 1") {
    auto result = runCheckTest("AsyncSignalName", R"(
module top(
  input logic clk_i,
  input logic rst_a,
  input logic d_i,
  output logic q_o
);
  always_ff @(posedge clk_i or negedge rst_a) begin
    if (!rst_a)
      q_o <= 1'b0;
    else
      q_o <= d_i;
  end
endmodule
)");
    CHECK(result);
}
