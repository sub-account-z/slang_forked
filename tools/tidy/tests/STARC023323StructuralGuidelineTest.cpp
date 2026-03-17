// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC023323StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC023323StructuralGuideline", R"(
module blackbox(output logic clk_o);
endmodule

module top;
  logic clk_from_bb, d, q;
  // black box output connected to clock pin
  blackbox u0(.clk_o(clk_from_bb));
  always_ff @(posedge clk_from_bb) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC023323StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC023323StructuralGuideline", R"(
module top(input logic clk_i);
  logic d, q;
  always_ff @(posedge clk_i) q <= d;
endmodule
)");
    CHECK(result);
}
