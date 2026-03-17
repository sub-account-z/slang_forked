// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022841aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022841aStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    casex (sel)  // casex without don't care condition
      4'b0000: y = 1'b0;
      4'b0001: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022841aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022841aStructuralGuideline", R"(
module top;
  logic [3:0] sel;
  logic y;
  always_comb begin
    casex (sel)
      4'b000x: y = 1'b0;  // proper don't care usage
      4'b001x: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
