// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022515aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022515aStructuralGuideline", R"(
module top;
  logic a, b;
  wire y;
  // non-tristate net driven by multiple drivers
  assign y = a;
  assign y = b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022515aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022515aStructuralGuideline", R"(
module top;
  logic a;
  wire y;
  assign y = a;
endmodule
)");
    CHECK(result);
}
