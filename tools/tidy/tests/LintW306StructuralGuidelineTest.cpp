// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW306StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW306StructuralGuideline", R"(
module top;
  integer i;
  real r;
  initial r = i + 1;  // integer-typed expression to real conversion
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW306StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW306StructuralGuideline", R"(
module top;
  integer i;
  real r;
  initial r = real'(i);
endmodule
)");
    CHECK(result);
}
