// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022841bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022841bStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    casez (sel)
      4'b00?1: y = 1'b0;  // improper don't care coding style
      4'b01??: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022841bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022841bStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    casez (sel)
      4'b00??: y = 1'b0;  // MSB don't cares
      4'b01??: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
