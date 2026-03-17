// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW164aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW164aStructuralGuideline", R"(
module top ;
    logic [1:0] y;
    logic [2:0] a;
    assign y = a + 1'b1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW164aStructuralGuideline", R"(
module top ;
    logic [3:0] y;
    logic [2:0] a;
    assign y = a;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW164aStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW164aStructuralGuideline", R"(
module top ;
    logic [3:0] y;
    logic [3:0] a;
    assign y = a[3:0];
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW164aStructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW164aStructuralGuideline", R"(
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
