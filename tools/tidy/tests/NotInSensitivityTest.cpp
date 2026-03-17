// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NotInSensitivity: violation case 1") {
    auto result = runCheckTest("NotInSensitivity", R"(
module test(in1, in2, out1);
  input in1, in2;
  output out1;

  reg out1;

  always @(in1)
out1 = in1 & in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NotInSensitivity: pass case 1") {
    auto result = runCheckTest("NotInSensitivity", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NotInSensitivity: pass case 2") {
    auto result = runCheckTest("NotInSensitivity", R"(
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
