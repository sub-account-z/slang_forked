// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW346StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW346StructuralGuideline", R"(
module top(input logic clk_a, input logic clk_b);
    task t;
        @(posedge clk_a);
        @(posedge clk_b);
    endtask
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW346StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW346StructuralGuideline", R"(
module top(input logic clk_a);
    task t;
        @(posedge clk_a);
    endtask
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW346StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW346StructuralGuideline", R"(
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
