// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ConcatenationUnsizedNumbers: violation case 1") {
    auto result = runCheckTest("ConcatenationUnsizedNumbers", R"(
module test();

parameter W1 = 1;
parameter W2 = 3'b1;
parameter int W3 = 1;
parameter [3:0] W4 = 1;
parameter W5 = 'b10101;

wire a;
wire b;
wire c;

assign a = { b , 1 } ;      // violation
assign b = { a , 'b101 } ; // violation
assign b = { a , 3'b101 } ; // no violation

assign c = { b , W1 }; //violation
assign c = { b , W2 };  // no violation
assign b = { a , W3 };  // no violation
assign b = { a , W4 };  // no violation
assign b = { a , W5 };  //violation

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ConcatenationUnsizedNumbers: pass case 1") {
    auto result = runCheckTest("ConcatenationUnsizedNumbers", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("ConcatenationUnsizedNumbers: pass case 2") {
    auto result = runCheckTest("ConcatenationUnsizedNumbers", R"(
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
