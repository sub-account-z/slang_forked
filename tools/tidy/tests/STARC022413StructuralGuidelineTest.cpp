// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022413StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022413StructuralGuideline", R"(
module top;
  logic d, en, rst_n, q;
  // latch with async reset
  always_latch begin
    if (!rst_n) q <= 1'b0;
    else if (en) q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022413StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022413StructuralGuideline", R"(
module top;
  logic d, en, q;
  always_latch
    if (en) q <= d;
endmodule
)");
    CHECK(result);
}
