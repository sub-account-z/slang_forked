// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC052332bClockingSignalSemantics: violation case 1") {
    auto result = runCheckTest("STARC052332bClockingSignalSemantics", R"(
module top(input logic clk_a, input logic clk_b, input logic rst_n, input logic d, output logic q);
    always @(negedge clk_a or negedge clk_b or negedge rst_n)
        if (!rst_n)
            q <= '0;
        else
            q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC052332bClockingSignalSemantics: pass case 1") {
    auto result = runCheckTest("STARC052332bClockingSignalSemantics", R"(
module top (
    input logic clk_i,
    input logic rst_ni
);
    logic d;
    logic q;
    always_ff @(posedge clk_i or negedge rst_ni) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC052332bClockingSignalSemantics: pass case 2") {
    auto result = runCheckTest("STARC052332bClockingSignalSemantics", R"(
module top(input logic clk_i, input logic d, output logic q);
    always_ff @(posedge clk_i)
        q <= d;
endmodule
)");
    CHECK(result);
}
