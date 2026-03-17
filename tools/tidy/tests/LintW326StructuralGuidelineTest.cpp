// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW326StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW326StructuralGuideline", R"(
module top;
    event ev;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW326StructuralGuideline: pass case 1") {
        auto result = runCheckTest("LintW326StructuralGuideline", R"(
module top;
    logic clk, rst_n, q;
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            q <= 1'b0;
        else
            q <= 1'b1;
    end
endmodule
")");
        CHECK(result);
}

TEST_CASE("LintW326StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW326StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW326StructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW326StructuralGuideline", R"(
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
