// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221032cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221032cStructuralGuideline", R"(
module top;
  logic [7:0] a;
  logic [3:0] b;
  logic [7:0] c;
  assign c = a + b;  // unequal length bit/arithmetic operands
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221032cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221032cStructuralGuideline", R"(
module top;
  logic [7:0] a, b, c;
  assign c = a + b;
endmodule
)");
    CHECK(result);
}
