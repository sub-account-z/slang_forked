// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022519StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022519StructuralGuideline", R"(
module top;
  logic en, a;
  wire [1:0] tri_out;
  assign tri_out = en ? {a, a} : 2'bzz;
  logic y;
  always_comb begin
    casex (tri_out)  // tristate in casex select
      2'b0?: y = 1'b0;
      default: y = 1'b1;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022519StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022519StructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    casex (sel)
      2'b0?: y = 1'b0;
      default: y = 1'b1;
    endcase
  end
endmodule
)");
    CHECK(result);
}
