// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW456aSuspiciousSensitivityList: violation case 1") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top ;
    reg a;
    reg b;
    always @(a or b) a = ~a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW456aSuspiciousSensitivityList: violation case 2") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top( in1, in2, out1 );
    input in1, in2;
    output out1;
    reg out1;

    always @(in1 or in2)
    begin
        out1 = ~ in2;
    end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW456aSuspiciousSensitivityList: violation case 3") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top ;
    reg a;
    reg b;
    reg y;
    always @(a or b)
        y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW456aSuspiciousSensitivityList: pass case 1") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW456aSuspiciousSensitivityList: pass case 2") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW456aSuspiciousSensitivityList: pass case 3") {
    auto result = runCheckTest("LintW456aSuspiciousSensitivityList", R"(
module top ;
    reg a;
    always @(a) a = ~a;
endmodule
)" );
    CHECK(result);
}
