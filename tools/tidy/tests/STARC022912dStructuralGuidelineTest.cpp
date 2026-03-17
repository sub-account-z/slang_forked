// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022912dStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022912dStructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; 1; i++) begin  // constant true termination condition
      if (i >= 8) break;
      out[i] = 1'b0;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022912dStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022912dStructuralGuideline", R"(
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
