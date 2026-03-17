// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021321aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021321aStructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic en, d, q;
  wire gated_rst = rst_ni & en;  // gated reset
  always_ff @(posedge clk_i or negedge gated_rst)
    if (!gated_rst) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021321aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021321aStructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d, q;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021321aStructuralGuideline: violation case 2") {
    auto result = runCheckTest("STARC021321aStructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni, input logic en);
  logic d, q;
  logic gated_rst;
  assign gated_rst = rst_ni & en;
  always_ff @(posedge clk_i or negedge gated_rst)
    if (!gated_rst) q <= 1'b0;
    else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}
