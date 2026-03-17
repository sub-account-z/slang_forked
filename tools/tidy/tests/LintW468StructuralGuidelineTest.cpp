// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW468StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW468StructuralGuideline", R"(
module top;
  logic [255:0] mem;
  logic [6:0] idx;
  logic y;
  assign y = mem[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW468StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW468StructuralGuideline", R"(
module top;
  logic [7:0] mem;
  logic [2:0] idx;
  logic y;
  assign y = mem[idx];
endmodule
)");
    CHECK(result);
}
