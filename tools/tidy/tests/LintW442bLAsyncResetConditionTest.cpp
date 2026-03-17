// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442bLAsyncResetCondition: violation case 1") {
    auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic enable, input logic d,
                     output logic q);
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n && enable)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: violation case 2") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic b, input logic d,
                     output logic q);
    always @(posedge clk or negedge rst_n) begin
        if (rst_n != b)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: violation case 3") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic enable, input logic d,
                     output logic q);
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n && enable)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: pass case 1") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: pass case 2") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    logic actual_reset;
    assign actual_reset = !rst_n;
    always @(posedge clk or posedge actual_reset) begin
        if (actual_reset)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: pass case 3") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always @(posedge clk or negedge rst_n)
        q <= d;
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW442bLAsyncResetCondition: pass case 4") {
        auto result = runCheckTest("LintW442bLAsyncResetCondition", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            q <= 1'b0;
        else
            q <= d;
    end
endmodule
)SV");
    CHECK(result);
}
