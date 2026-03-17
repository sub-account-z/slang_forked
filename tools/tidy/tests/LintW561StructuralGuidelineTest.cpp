// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW561StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW561StructuralGuideline", R"(
module top;
  logic [7:0] data;
  assign data = 0'b0;  // zero-width based number
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW561StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW561StructuralGuideline", R"(
module top;
  logic [7:0] data;
  assign data = 8'b0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW561StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW561StructuralGuideline", R"(
module top;
  logic [7:0] data;
  // 0'b0 in a comment should not matter
  assign data = 8'b1;
endmodule
)");
    CHECK(result);
}
