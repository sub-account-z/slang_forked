// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW182hStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW182hStructuralGuideline", R"(
module test(y,s0,d1,d0);
input s0, d1, d0;
output y;
tri1 y;
  assign y = s0 ? d0 : d1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW182hStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW182hStructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW182hStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW182hStructuralGuideline", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic y;
    child u0(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
