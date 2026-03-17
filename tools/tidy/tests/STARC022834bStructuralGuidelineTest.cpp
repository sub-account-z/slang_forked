// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022834bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022834bStructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic a, y;
  always_comb begin
    case (sel)
      2'b00: a = 1'b0;
      2'b01: a = 1'b1;
      default: a = 1'bx;
    endcase
    y = a ? 1'b1 : 1'b0;  // don't-care signal in ternary
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022834bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022834bStructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic a, y;
  always_comb begin
    case (sel)
      2'b00: a = 1'b0;
      2'b01: a = 1'b1;
      default: a = 1'b0;
    endcase
    y = a ? 1'b1 : 1'b0;
  end
endmodule
)");
    CHECK(result);
}
