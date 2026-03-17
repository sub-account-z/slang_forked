// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW308StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW308StructuralGuideline", R"(
module top;
  real r;
  integer i;
  initial i = r + 1.0;  // real-typed expression to integer conversion
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW308StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW308StructuralGuideline", R"(
module top;
  real r;
  integer i;
  initial i = integer'(r);
endmodule
)");
    CHECK(result);
}
