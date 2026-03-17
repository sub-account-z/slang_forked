// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ExpressionParen: violation case 1") {
    auto result = runCheckTest("ExpressionParen", R"(
module test(in1, in2, in3, sel, out);
  input          in1, in2, in3;
  input    [3:0] sel;
  output          out;
  reg  out;
   always @(in1 or in2 or  in3 or sel)
    begin
     case(sel)
4'h0 :   out = in1 + in1 - in3;
      4'h1 :   out = in2 * in2 - in3;
      4'h2 :   out = (in3 + in1) -  in2 / in3;
4'h3 :   out = (in2 - in1) + in3;
      default :   out = in2;
     endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ExpressionParen: pass case 1") {
    auto result = runCheckTest("ExpressionParen", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("ExpressionParen: pass case 2") {
    auto result = runCheckTest("ExpressionParen", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic y;
    child u0(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
