// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW479StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW479StructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i = i) begin  // not properly incremented
      out[i] = 1'b0;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW479StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW479StructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i = i + 1) begin
      out[i] = 1'b0;
    end
  end
endmodule
)");
    CHECK(result);
}
