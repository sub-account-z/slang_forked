// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW504StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW504StructuralGuideline", R"(
module m;
        integer i;
       mm1 u1(.a(i));
mm1 u2(.a(2));
endmodule

module mm1(input a);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW504StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW504StructuralGuideline", R"(
module top(output O);
integer i;

test    ins1 (.A(4'h4-2),.Q(O));  //Violation under STRICT
test    ins2 (.A(4'h3),.Q(O));   //No violation
test    ins4 (.A(4'h4-i),.Q(O));  //Violation under STRICT
endmodule

module test (input A,Q);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW504StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW504StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW504StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW504StructuralGuideline", R"(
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
