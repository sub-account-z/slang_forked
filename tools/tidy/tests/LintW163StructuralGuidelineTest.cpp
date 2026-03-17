// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW163StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW163StructuralGuideline", R"(
module top;
  logic [3:0] small_sig;
  assign small_sig = 32'hFFFF_FFFF;  // truncation in constant integer conversion
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW163StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW163StructuralGuideline", R"(
module top;
  logic [3:0] small_sig;
  assign small_sig = 4'hF;
endmodule
)");
    CHECK(result);
}
