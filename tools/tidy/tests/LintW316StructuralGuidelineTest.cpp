// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW316StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW316StructuralGuideline", R"(
module test(in1,in2,out);
input [7:0] in1;
input [7:0] in2;
output [7:0] out;
reg [7:0] out;

integer n,m,l;

always @(in1 or in2)
begin
out = in1 & in2;
n = m[31:16] + l[15:0];
end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW316StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW316StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW316StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW316StructuralGuideline", R"(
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
