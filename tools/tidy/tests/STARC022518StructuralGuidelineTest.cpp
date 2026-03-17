// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022518StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022518StructuralGuideline", R"(
module top;
  logic en, a;
  wire [1:0] tri_out;
  assign tri_out = en ? {a, a} : 2'bzz;
  logic y;
  always_comb begin
    case (tri_out)  // tristate in case select
      2'b00: y = 1'b0;
      default: y = 1'b1;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022518StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022518StructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    case (sel)
      2'b00: y = 1'b0;
      default: y = 1'b1;
    endcase
  end
endmodule
)");
    CHECK(result);
}
