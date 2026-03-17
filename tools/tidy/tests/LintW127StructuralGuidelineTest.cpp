// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW127StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW127StructuralGuideline", R"(
module top;
  logic a, y;
  assign #(1'bx) y = a;  // delay contains X
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW127StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW127StructuralGuideline", R"(
module top;
  logic a, y;
  assign #1 y = a;
endmodule
)");
    CHECK(result);
}
