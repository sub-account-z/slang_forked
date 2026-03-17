// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW576StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW576StructuralGuideline", R"(
module top;
  logic [7:0] a, b;
  logic y;
  assign y = a && b;  // logical operation on vector
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW576StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW576StructuralGuideline", R"(
module top;
  logic a, b;
  logic y;
  assign y = a && b;
endmodule
)");
    CHECK(result);
}
