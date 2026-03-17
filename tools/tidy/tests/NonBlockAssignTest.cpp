// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NonBlockAssign: violation case 1") {
    auto result = runCheckTest("NonBlockAssign", R"(
module NonBlockAssign_mod(out, in1, in2, clk);
  output out;
  input in1, in2, clk;
  reg out;
  always @ (posedge clk)
   out = #2 in1 | in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonBlockAssign: pass case 1") {
    auto result = runCheckTest("NonBlockAssign", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NonBlockAssign: pass case 2") {
    auto result = runCheckTest("NonBlockAssign", R"(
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

TEST_CASE("NonBlockAssign: pass case 3") {
    auto result = runCheckTest("NonBlockAssign", R"(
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
