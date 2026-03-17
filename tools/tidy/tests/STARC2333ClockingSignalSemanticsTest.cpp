// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC2333ClockingSignalSemantics: violation case 1") {
    auto result = runCheckTest("STARC2333ClockingSignalSemantics", R"(
module top(input logic clk_a, input logic clk_b, input logic d, output logic q);
    always_ff @(posedge clk_a or posedge clk_b)
        q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC2333ClockingSignalSemantics: pass case 1") {
    auto result = runCheckTest("STARC2333ClockingSignalSemantics", R"(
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

TEST_CASE("STARC2333ClockingSignalSemantics: pass case 2") {
    auto result = runCheckTest("STARC2333ClockingSignalSemantics", R"(
module top(input logic clk_i, input logic rst_ni, input logic d, output logic q);
    always_ff @(posedge clk_i or negedge rst_ni)
        if (!rst_ni)
            q <= '0;
        else
            q <= d;
endmodule
)");
    CHECK(result);
}
