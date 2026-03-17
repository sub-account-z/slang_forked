// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022517StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022517StructuralGuideline", R"(
module top;
  logic en, a, y;
  wire tri_out;
  assign tri_out = en ? a : 1'bz;
  always_comb begin
    if (tri_out) y = 1'b1;  // tristate in if condition
    else y = 1'b0;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022517StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022517StructuralGuideline", R"(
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
