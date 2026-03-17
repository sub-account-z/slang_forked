// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW414ProceduralAssignmentStyle: violation case 1") {
    auto result = runCheckTest("LintW414ProceduralAssignmentStyle", R"(
module top (
    input logic clk
);
    always @(in1 or in2)
      clk <= in1;
    always @(posedge clk) //used as a clock
      out1 <= in1 & in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW414ProceduralAssignmentStyle: violation case 2") {
    auto result = runCheckTest("LintW414ProceduralAssignmentStyle", R"(
module test3(set, reset, p, q);
input set, reset;
output p, q;
reg p, q;

always @ (posedge p)
  q <= set;
always @(set or reset)
begin
  p <= set & reset;
  q <= set | reset;
end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW414ProceduralAssignmentStyle: pass case 1") {
    auto result = runCheckTest("LintW414ProceduralAssignmentStyle", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW414ProceduralAssignmentStyle: pass case 2") {
    auto result = runCheckTest("LintW414ProceduralAssignmentStyle", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d;
endmodule
)");
    CHECK(result);
}
