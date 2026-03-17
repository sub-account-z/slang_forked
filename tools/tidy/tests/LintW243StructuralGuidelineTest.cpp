// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW243StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module top;
    task automatic t1;
        t1();
    endtask

    initial t1();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW243StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module taskloop(input logic in1, input logic in2, output logic out1);
    task automatic t1(output logic o2, input logic i1, input logic i2);
        o2 = i1 ^ i2;
        t1(o2, i1, i2);
  endtask

    always_comb begin
        t1(out1, in1, in2);
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW243StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module top;
    task automatic t1(input logic en);
        if (en)
            t1(1'b0);
    endtask

    initial t1(1'b1);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW243StructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module top;
    task automatic t1;
        t2();
    endtask

    task automatic t2;
        t1();
    endtask

    initial t1();
endmodule
")");
    CHECK_FALSE(result);
}

TEST_CASE("LintW243StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW243StructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
module top;
    task automatic t1;
        t2();
    endtask

    task automatic t2;
    endtask

    initial t1();
endmodule
")");
    CHECK(result);
}

TEST_CASE("LintW243StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW243StructuralGuideline", R"(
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
