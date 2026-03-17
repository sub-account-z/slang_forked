// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW481aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW481aStructuralGuideline", R"(
module top;
  logic [7:0] out;
  integer j;
  always_comb begin
    j = 0;
    for (int i = 0; j < 8; i++) begin  // step var i != condition var j
      out[i] = 1'b0;
      j = j + 1;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW481aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW481aStructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i++) begin
      out[i] = 1'b0;
    end
  end
endmodule
)");
    CHECK(result);
}
