// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW429TaskInSequentialBlock: violation case 1") {
    auto result = runCheckTest("LintW429TaskInSequentialBlock", R"SV(
module top;
    reg r, clk;
    always @(posedge clk) begin
        r <= ~r;
        t1;
    end

    task t1;
    endtask
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW429TaskInSequentialBlock: violation case 2") {
    auto result = runCheckTest("LintW429TaskInSequentialBlock", R"SV(
module top;
    logic clk;
    logic d;
    logic q;

    always_ff @(posedge clk) begin
        q <= d;
        t1();
    end

    task automatic t1;
    endtask
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW429TaskInSequentialBlock: pass case 1") {
    auto result = runCheckTest("LintW429TaskInSequentialBlock", R"SV(
module top;
    logic d, clk, q;
    always @(posedge clk) begin
        q <= d;
    end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW429TaskInSequentialBlock: pass case 2") {
    auto result = runCheckTest("LintW429TaskInSequentialBlock", R"SV(
module top;
    logic d;
    logic en;
    logic q;

    always @(en or d) begin
        q = d;
        t1;
    end

    task t1;
    endtask
endmodule
)SV");
    CHECK(result);
}
