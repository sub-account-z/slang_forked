// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221032aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221032aStructuralGuideline", R"(
module top;
  logic [7:0] a;
  logic [3:0] b;
  logic y;
  assign y = (a == b);  // unequal width logical comparison
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221032aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221032aStructuralGuideline", R"(
module top;
  logic [7:0] a, b;
  logic y;
  assign y = (a == b);
endmodule
)");
    CHECK(result);
}
