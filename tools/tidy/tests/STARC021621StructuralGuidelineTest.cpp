// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021621StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC021621StructuralGuideline", R"(
module top(input logic clk_i, output logic out);
  logic q, d;
  always_ff @(posedge clk_i) q <= d;
  assign out = q & d;  // output driven by combo logic, not FF
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021621StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC021621StructuralGuideline", R"(
module top(input logic clk_i, output logic out);
  logic d;
  always_ff @(posedge clk_i) out <= d;
endmodule
)");
    CHECK(result);
}
