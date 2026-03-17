// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221014cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221014cStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    case (sel)
      4'b1x0x: y = 1'b1;  // X in case statement
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221014cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221014cStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    case (sel)
      4'b1001: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
