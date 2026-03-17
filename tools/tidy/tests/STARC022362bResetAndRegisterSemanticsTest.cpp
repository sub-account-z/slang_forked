// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022362bResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("STARC022362bResetAndRegisterSemantics", R"(
module test(IN1, RESET, CLK, OUT1);
  input [3:0] IN1;
  input RESET, CLK;
  output [3:0] OUT1;

  reg [3:0] OUT1;

  always @(posedge RESET or posedge CLK)
    begin
      if(RESET) OUT1 = 3'b000;
      else OUT1 = IN1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362bResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("STARC022362bResetAndRegisterSemantics", R"(
module top(input logic clk, input logic rst, input logic d, output logic q);
        always @(posedge clk or posedge rst)
            if (rst)
                q <= '0;
            else
                q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362bResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("STARC022362bResetAndRegisterSemantics", R"(
module top(input logic clk, input logic rst_n, input logic set, input logic d,
           output logic q);
        always @(posedge clk or negedge rst_n or posedge set)
            if (!rst_n)
                q <= '0;
            else if (set)
                q <= 1'b1;
            else
                q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362bResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("STARC022362bResetAndRegisterSemantics", R"(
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

TEST_CASE("STARC022362bResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("STARC022362bResetAndRegisterSemantics", R"(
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
