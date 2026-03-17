// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("BadimplicitSM2: violation case 1") {
    auto result = runCheckTest("BadimplicitSM2", R"(
module dut(out1);
output out1;
reg out1, a, b, clk;
always
  begin
    @(posedge clk) out1 <= a;
    @(negedge clk) out1 <= b;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BadimplicitSM2: violation case 2") {
    auto result = runCheckTest("BadimplicitSM2", R"(
module test(out1,out2);
output out1,out2;
reg out1,out2,a,c,clk;
always
  begin
    @(posedge clk) out1 <= c;
    @(negedge clk) out2 <= a;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BadimplicitSM2: pass case 1") {
    auto result = runCheckTest("BadimplicitSM2", R"(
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

TEST_CASE("BadimplicitSM2: pass case 2") {
    auto result = runCheckTest("BadimplicitSM2", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
