// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW210StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW210StructuralGuideline", R"(
module top(input in, mis, output q);
test u2(mis);
endmodule
module test(input in1, input in2);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW210StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW210StructuralGuideline", R"(
module test(input logic a, input logic b);
endmodule
module top;
test u2(1'b0);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW210StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW210StructuralGuideline", R"(
module test(input logic x, input logic y, input logic z);
endmodule
module top;
test u3(1'b0, 1'b1);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW210StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW210StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW210StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW210StructuralGuideline", R"(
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
