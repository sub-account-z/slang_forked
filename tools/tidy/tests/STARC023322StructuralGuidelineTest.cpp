// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC023322StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC023322StructuralGuideline", R"(
module blackbox(input logic clk_i, input logic rst_ni, output logic y);
endmodule

module top(input logic clk_i, input logic rst_ni);
  logic y;
  // clock/reset connected to black box
  blackbox u0(.clk_i(clk_i), .rst_ni(rst_ni), .y(y));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC023322StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC023322StructuralGuideline", R"(
module known_mod(input logic clk_i, output logic y);
  always_ff @(posedge clk_i) y <= 1'b0;
endmodule

module top(input logic clk_i);
  logic y;
  known_mod u0(.clk_i(clk_i), .y(y));
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC023322StructuralGuideline: violation case 2") {
  auto result = runCheckTest("STARC023322StructuralGuideline", R"(
module blackbox(input logic clk_i, output logic y);
endmodule

module top(input logic clk_i);
  logic y;
  blackbox u0(.clk_i(clk_i), .y(y));
endmodule
)" );
  CHECK_FALSE(result);
}
