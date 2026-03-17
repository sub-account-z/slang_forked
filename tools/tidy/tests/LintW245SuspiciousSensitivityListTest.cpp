// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW245SuspiciousSensitivityList: violation case 1") {
    auto result = runCheckTest("LintW245SuspiciousSensitivityList", R"(
module top (
    input logic clk
);
    always @( clk )
    begin
    end

    always @( clk | clk1)
    begin
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW245SuspiciousSensitivityList: pass case 1") {
    auto result = runCheckTest("LintW245SuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW245SuspiciousSensitivityList: pass case 2") {
    auto result = runCheckTest("LintW245SuspiciousSensitivityList", R"(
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

TEST_CASE("LintW245SuspiciousSensitivityList: pass case 3") {
    auto result = runCheckTest("LintW245SuspiciousSensitivityList", R"(
module top;
    logic a;
    logic b;
    logic y;
    // Legacy note: @(a || b) was once written here and should not affect linting.
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}
