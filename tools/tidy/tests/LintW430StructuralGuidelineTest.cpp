// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW430StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW430StructuralGuideline", R"(
module W430_mod1(in1,clk,out1,out2);
  input in1,clk;
  output reg out1,out2;

initial
  begin
    out1 = 1'b0;
    out2 = 1'b0;
  end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW430StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW430StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW430StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW430StructuralGuideline", R"(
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
