// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW528AssignedButNeverRead: violation case 1") {
    auto result = runCheckTest("LintW528AssignedButNeverRead", R"(
module test1(input logic a, input logic b, output logic y);
    logic tmp;
    always_comb begin
        tmp = a & b;
        y = a;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW528AssignedButNeverRead: violation case 2") {
    auto result = runCheckTest("LintW528AssignedButNeverRead", R"(
module test2(input logic clk, input logic d);
    logic stale_q;
    always_ff @(posedge clk)
        stale_q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW528AssignedButNeverRead: violation case 3") {
    auto result = runCheckTest("LintW528AssignedButNeverRead", R"(
module mod(input logic req, input logic grant, output logic y);
    logic flag;
    always_comb begin
        flag = req;
        y = grant;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW528AssignedButNeverRead: pass case 1") {
    auto result = runCheckTest("LintW528AssignedButNeverRead", R"(
module top (
    output logic y
);
    logic a;
    logic b;
    logic tmp;
    always_comb begin tmp = a & b; y = tmp; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW528AssignedButNeverRead: pass case 2") {
    auto result = runCheckTest("LintW528AssignedButNeverRead", R"(
module top (
    input logic clk,
    output logic y
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; assign y = q;
endmodule
)");
    CHECK(result);
}
