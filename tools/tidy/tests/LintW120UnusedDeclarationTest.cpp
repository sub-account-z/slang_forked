// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW120UnusedDeclaration: violation case 1") {
    auto result = runCheckTest("LintW120UnusedDeclaration", R"(
module W120_mod2(in1, clk, out1);
  input [2:0] in1;
  input clk;
  output [2:0] out1;
  reg [2:0] out1;

  wire [4:0] net;
  always@(posedge clk)
    #20 out1 <= in1;

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW120UnusedDeclaration: violation case 2") {
    auto result = runCheckTest("LintW120UnusedDeclaration", R"(
module W120_top(i1, clock, o1);
 inout [2:0] i1;
 input clock;
 output [2:0] o1;

  W120_mod my_mod(i1, clock, o1);

endmodule

module W120_mod(in1, clk, out1);
 input [2:0] in1;
 input clk;
 output [2:0] out1;
 reg [2:0] out1;

 wire [2:0] net;
 wire [1:0] never_used;
 always@(posedge clk)
    #20 out1 <= in1 & net;

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW120UnusedDeclaration: pass case 1") {
    auto result = runCheckTest("LintW120UnusedDeclaration", R"(
module top ;
    logic y;
    logic used_sig; assign y = used_sig;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW120UnusedDeclaration: pass case 2") {
    auto result = runCheckTest("LintW120UnusedDeclaration", R"(
module top ;
    logic y;
    logic [4:0] net; assign y = net[2];
endmodule
)");
    CHECK(result);
}
