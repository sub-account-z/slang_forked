// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022312bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022312bStructuralGuideline", R"(
module top(input logic clk_i);
  reg q;
  always @(posedge clk_i) begin
    assign q = 1'b1;
    deassign q;  // deassign statement
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022312bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022312bStructuralGuideline", R"(
module top(input logic clk_i);
  logic q;
  always_ff @(posedge clk_i)
    q <= 1'b1;
endmodule
)");
    CHECK(result);
}
