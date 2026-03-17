// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DuplicateCase: violation case 1") {
    auto result = runCheckTest("DuplicateCase", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    case (sel)
      2'b00: y = 1'b0;
      2'b01: y = 1'b1;
      2'b00: y = 1'b0;  // duplicate condition
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DuplicateCase: pass case 1") {
    auto result = runCheckTest("DuplicateCase", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    case (sel)
      2'b00: y = 1'b0;
      2'b01: y = 1'b1;
      2'b10: y = 1'b0;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
