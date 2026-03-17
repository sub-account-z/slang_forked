// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW422MultipleClocksInEventControl: violation case 1") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top ;
    always @(posedge clk1 or posedge clk2) ...
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: violation case 2") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module mod(in1, in2, clk1, clk2, out1);
input in1, in2;
input clk1, clk2;
output out1;
reg out1;

  always@(posedge clk1 or posedge clk2)
    out1 = in1 ^ in2;

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: violation case 3") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top(input logic clk1, input logic clk2, input logic d, output logic q);
    always_ff @(posedge clk1 or posedge clk2)
        q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: pass case 1") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: pass case 2") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb unique case (sel) 1'b0: y = a; 1'b1: y = b; endcase
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: pass case 3") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top(input logic clk, input logic d, output logic q);
    always_ff @(posedge clk)
        q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW422MultipleClocksInEventControl: pass case 4") {
    auto result = runCheckTest("LintW422MultipleClocksInEventControl", R"(
module top(input logic clk, input logic rst, input logic d, output logic q);
    always_ff @(posedge clk or posedge rst)
        if (rst)
            q <= '0;
        else
            q <= d;
endmodule
)"
    );
    CHECK(result);
}
