// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("Mixedsenselist: violation case 1") {
    auto result = runCheckTest("Mixedsenselist", R"(
module top (
    input logic clock,
    input logic reset
);
    logic d;
    logic q;
    always @(posedge clock or reset)
      q = d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("Mixedsenselist: pass case 1") {
    auto result = runCheckTest("Mixedsenselist", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("Mixedsenselist: pass case 2") {
    auto result = runCheckTest("Mixedsenselist", R"(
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
