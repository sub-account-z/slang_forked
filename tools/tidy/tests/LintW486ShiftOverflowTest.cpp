// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW486ShiftOverflow: violation case 1") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module top ;
    wire [2:0] net1, net2;
    assign net1 = net2 << 1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW486ShiftOverflow: violation case 2") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module top ;
    wire [4:0] w1;
    assign w1 = 3'b1 << 2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW486ShiftOverflow: violation case 3") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module mod(in1, clk, sel, out1);
  input [2:0] in1;
  input clk, sel;
  output [2:0] out1;
  reg [2:0] out1;

  always @(posedge clk)
    if(sel)
      out1 = in1;
    else
      out1 = in1 << 1;    //violation(Rhs width (Expr: '(in1 << 1)') is more than lhs Lhs width (Expr: 'out1'), this may cause overflow)

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW486ShiftOverflow: violation case 4") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module top ();

wire [4:0]a;
reg [1:0] b;
assign a[3:0] = 1 << b; //Violation by default
assign a[3:0] = 'b11 << b; //Violation by default
assign a[3:0] = 'd13 << b; //Violation by default
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW486ShiftOverflow: pass case 1") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module top ;
    logic y;
    logic signed [7:0] a, b; assign y = a + b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW486ShiftOverflow: pass case 2") {
    auto result = runCheckTest("LintW486ShiftOverflow", R"(
module top ;
    logic y;
    logic [7:0] a; assign y = a << 1;
endmodule
)");
    CHECK(result);
}
