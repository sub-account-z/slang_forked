// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022415StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022415StructuralGuideline", R"(
module top;
  logic d, en, q1, q2;
  // two-level latches on same clock phase
  always_latch if (en) q1 <= d;
  always_latch if (en) q2 <= q1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022415StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022415StructuralGuideline", R"(
module top;
  logic d, en1, en2, q1, q2;
  always_latch if (en1) q1 <= d;
  always_latch if (en2) q2 <= q1;
endmodule
)");
    CHECK(result);
}
