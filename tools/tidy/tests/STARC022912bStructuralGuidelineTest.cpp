// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022912bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022912bStructuralGuideline", R"(
module top;
  logic [7:0] out;
  integer limit;
  always_comb begin
    limit = 8;
    for (int i = 0; i < limit; i++)  // non-constant termination
      out[i] = 1'b0;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022912bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022912bStructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i++)
      out[i] = 1'b0;
  end
endmodule
)");
    CHECK(result);
}
