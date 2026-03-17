// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021434StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021434StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i) q <= d;
  logic y;
  assign y = clk_i & d;  // clock used as non-clock signal
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021434StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021434StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021434StructuralGuideline: pass case 2") {
    auto result = runCheckTest("STARC021434StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni, input logic flush_i);
  logic q;
  logic valid_o;
  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni)
      q <= 1'b0;
    else
      q <= 1'b1;
  end
  assign valid_o = !flush_i && !rst_ni;
endmodule
")");
    CHECK(result);
}
