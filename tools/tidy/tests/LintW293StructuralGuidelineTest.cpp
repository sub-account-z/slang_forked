// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW293StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW293StructuralGuideline", R"(
module top;
    function real scale(input logic a);
        scale = a ? 1.0 : 0.0;
    endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW293StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW293StructuralGuideline", R"(
module top;
    function shortreal gain(input logic a);
        gain = a ? 1.5 : 0.5;
    endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW293StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW293StructuralGuideline", R"(
module top;
    function realtime delay_value(input logic a);
        delay_value = a ? 2.5ns : 0.0ns;
    endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW293StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW293StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW293StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW293StructuralGuideline", R"(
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
