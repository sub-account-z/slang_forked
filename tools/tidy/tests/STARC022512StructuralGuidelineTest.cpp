// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022512StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022512StructuralGuideline", R"(
module top;
  logic a, en, y;
  // logic in tristate enable condition
  assign y = (a & en) ? a : 1'bz;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022512StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022512StructuralGuideline", R"(
module top;
  logic a, en, y;
  assign y = en ? a : 1'bz;
endmodule
)");
    CHECK(result);
}
