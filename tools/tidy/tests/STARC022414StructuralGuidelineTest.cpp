// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022414StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022414StructuralGuideline", R"(
module top;
  logic a, b, en1, en2;
  // combinational loop through latches
  always_latch if (en1) a <= b;
  always_latch if (en2) b <= a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022414StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022414StructuralGuideline", R"(
module top;
  logic d, en, q;
  always_latch
    if (en) q <= d;
endmodule
)");
    CHECK(result);
}
