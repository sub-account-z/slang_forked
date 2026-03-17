// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW192StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW192StructuralGuideline", R"(
module top;
  logic a;
  always_comb begin
    begin end  // empty block
    a = 1'b0;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW192StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW192StructuralGuideline", R"(
module top;
  logic a;
  always_comb begin
    a = 1'b0;
  end
endmodule
)");
    CHECK(result);
}
