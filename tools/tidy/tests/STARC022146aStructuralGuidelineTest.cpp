// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022146aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022146aStructuralGuideline", R"(
module top;
  logic a;
  logic y;
  assign y = |a;  // reduction of single-bit expression
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022146aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022146aStructuralGuideline", R"(
module top;
  logic [7:0] a;
  logic y;
  assign y = |a;
endmodule
)");
    CHECK(result);
}
