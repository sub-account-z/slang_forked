// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW126StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW126StructuralGuideline", R"(
module top;
  logic a, y;
  assign #1.5 y = a;  // non-integer delay
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW126StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW126StructuralGuideline", R"(
module top;
  logic a, y;
  assign #1 y = a;
endmodule
)");
    CHECK(result);
}
