// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LINTMultiassignNoblockingSignal: violation case 1") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y <= a & b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LINTMultiassignNoblockingSignal: violation case 2") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q = d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LINTMultiassignNoblockingSignal: violation case 3") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top ;
    logic d;
    logic q;
    always q = d; // legacy always syntax under style policy
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LINTMultiassignNoblockingSignal: pass case 1") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LINTMultiassignNoblockingSignal: pass case 2") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LINTMultiassignNoblockingSignal: pass case 3") {
    auto result = runCheckTest("LINTMultiassignNoblockingSignal", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic [7:0] regs [0:3];
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            for (int i = 0; i < 4; i = i + 1)
                regs[i] <= '0;
        end
    end
endmodule
)");
    CHECK(result);
}
