// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: violation case 1") {
    auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always @(posedge clk or negedge rst_n) begin
        q <= d;
        if (!rst_n)
            q <= 1'b0;
    end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: violation case 2") {
    auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always @(posedge clk or negedge rst_n)
        q <= d;
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: violation case 3") {
    auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
module top(input logic clk, input logic rst_n, input logic d, output logic q);
    always_ff @(posedge clk or negedge rst_n) begin
        q <= d;
        if (!rst_n)
            q <= 1'b0;
    end
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: pass case 1") {
        auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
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

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: pass case 2") {
        auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
module top(input logic clk, input logic d, output logic q);
    always @(posedge clk) begin
        q <= d;
    end
endmodule
    )SV");
    CHECK(result);
}

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: pass case 3") {
        auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
module top;
        logic d;
        logic en;
        logic q;
        always_comb begin q = 1'b0; if (en) q = d; end
endmodule
    )SV");
    CHECK(result);
}

TEST_CASE("LintW442aLAsyncAlwaysFirstIf: pass case 4") {
        auto result = runCheckTest("LintW442aLAsyncAlwaysFirstIf", R"SV(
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
