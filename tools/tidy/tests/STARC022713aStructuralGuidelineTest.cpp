// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022713aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022713aStructuralGuideline", R"(
module top;
  logic a, y;
  // combinational if without else
  always_comb begin
    if (a) y = 1'b1;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022713aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022713aStructuralGuideline", R"(
module top;
  logic a, y;
  always_comb begin
    if (a) y = 1'b1;
    else y = 1'b0;
  end
endmodule
)");
    CHECK(result);
}
