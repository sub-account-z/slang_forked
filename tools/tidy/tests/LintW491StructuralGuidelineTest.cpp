// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW491StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW491StructuralGuideline", R"(
module top;
  logic [7:0] sel;
  logic y;
  always_comb begin
    case (sel)
      9'h?0: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW491StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW491StructuralGuideline", R"(
module top;
  logic [7:0] sel;
  logic y;
  always_comb begin
    case (sel)
      8'h?0: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)" );
    CHECK(result);
}

TEST_CASE("LintW491StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW491StructuralGuideline", R"(
module top;
  logic [7:0] sel;
  logic y;
  always_comb begin
    case (sel)
      2'b?0: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
