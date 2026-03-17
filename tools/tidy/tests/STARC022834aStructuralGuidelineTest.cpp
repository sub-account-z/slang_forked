// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022834aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022834aStructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic a, y;
  always_comb begin
    case (sel)
      2'b00: a = 1'b0;
      2'b01: a = 1'b1;
      default: a = 1'bx;  // don't care in default
    endcase
    if (a) y = 1'b1;  // signal with don't care used in if
    else y = 1'b0;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022834aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022834aStructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic a, y;
  always_comb begin
    case (sel)
      2'b00: a = 1'b0;
      2'b01: a = 1'b1;
      default: a = 1'b0;
    endcase
    if (a) y = 1'b1;
    else y = 1'b0;
  end
endmodule
)");
    CHECK(result);
}
