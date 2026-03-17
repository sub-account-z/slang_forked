// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW484StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    reg [2:0] a;
    a = a + 1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    reg [2:0] a;
    reg [2:0] b;
    reg [1:0] c;
    a = b + 1;
    a = c + 1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [2:0] a, b, c;
      assign a = 3'b101 + 3'b110; //RHS is static
      assign a = b + c + 1;  //RHS is non-static with static part
      assign a = b + 5;      //RHS is non-static with static part
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [2:0] a, b, c;
     assign b = c + 1; //Will flag with strict set to yes
    assign a = b + c + 5; //Not a counter, will not be flagged
                         //with strict set to yes
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [1:0] out;
    assign out = 2'b10 + 1'b1;
    assign out = 2'b10 + 2'b11;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 6") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [11:0] b;
    wire [3:0] c;
    assign b = 12'hFF0 + c;
      assign b = 12'hFF1 + c;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 7") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [2:0] b,c;
    wire [3:0] result;
    wire [5:0] out

    assign result = {b[0],b} + {c[0],c};// LSB added to carry
    assign result = {b[2],b} + {c[2],c};// MSB added to carry
    assign out = {{2{b[2]}},b[2],b} + {{2{c[2]}},c[2],c};// MSB added to carry
    assign out = {{3{b[2]}},b[2],b[2:1]} + {{3{c[2]}},c[2],c[2:1]};// MSB added to carry
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 8") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top ;
    wire [6:0] a;
    wire [3:0] b;
    wire [2:0] c;
    assign a = {b, 3'b0} + c;
    assign a = {3'b111} + {b, 3'b0};
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: violation case 9") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module top();
wire [5:0] a1;
reg a,b,c,d,e,f,g,h,i,j;
assign a1[4:0] =   {4'b0,a} +  ({4'b0, b} + ({4'b0, c} +
({4'b0, d} + ({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0,
h})))))) ;    //8 terms, no violation
assign a1[4:0] =   {4'b0,a} +  ({4'b0, b} + ({4'b0, c} +
({4'b0, d} + ({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0,
h})))))) + {4'b0,a} + ({4'b0, b} + ({4'b0, c} + ({4'b0, d} +
({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0, h})))))) +
{4'b0,a} + ({4'b0, b} + ({4'b0, c} + ({4'b0, d} + ({4'b0, e}
+ ({4'b0, f} + ({4'b0, g} + {4'b0, h})))))) + {4'b0, b};
// 25 terms, no violation
assign a1[4:0] =   {4'b0,a} + ({4'b0, b} + ({4'b0, c} +
({4'b0, d} + ({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0,
h})))))) + {4'b0,a} + ({4'b0, b} + ({4'b0, c} + ({4'b0, d} +({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0, h})))))) +
{4'b0,a} + ({4'b0, b} + ({4'b0, c} + ({4'b0, d} + ({4'b0, e} + ({4'b0, f} + ({4'b0, g} + {4'b0, h})))))) + {4'b0, b} + {4'b0, b};     //26 terms, no violation by default, violation is reported when parameter HANDLE_LARGE_EXPR is set
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW484StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW484StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW484StructuralGuideline", R"(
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
