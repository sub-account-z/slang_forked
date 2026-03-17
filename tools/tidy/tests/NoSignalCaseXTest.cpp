// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoSignalCaseX: violation case 1") {
    auto result = runCheckTest("NoSignalCaseX", R"(
module top ;
    reg data_out;
    reg clk, sel;
    reg[4:0] a_1, b_1;
    wire i, j;

    always @(posedge clk)
      casex (sel)
        a_1: data_out <= 2'b01;
        {b_1[3], b_1[2]}: data_out <= 2'b11;
        i: data_out <= 2'b10;
        j: data_out <= 2'b00;
        default : data_out <= 2'b0x;
      endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoSignalCaseX: pass case 1") {
    auto result = runCheckTest("NoSignalCaseX", R"(
module top ;
    reg data_out;
    reg clk, sel;

    always @(posedge clk)
      casex (sel)
        4'b1xxx: data_out <= 2'b01;
        4'b01xx: data_out <= 2'b11;
        4'b001x: data_out <= 2'b10;
        4'b0001: data_out <= 2'b00;
        default : data_out <= 2'b00;
      endcase
endmodule
)");
    CHECK(result);
}
