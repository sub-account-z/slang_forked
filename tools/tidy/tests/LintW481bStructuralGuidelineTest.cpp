// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW481bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW481bStructuralGuideline", R"(
module top;
  logic [7:0] out;
  integer j;
  always_comb begin
    for (int i = 0; i < 8; j = j + 1) begin  // init var i != step var j
      out[i] = 1'b0;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW481bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW481bStructuralGuideline", R"(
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
