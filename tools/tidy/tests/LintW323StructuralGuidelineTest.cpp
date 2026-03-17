// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW323StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW323StructuralGuideline", R"(
module child_a(inout logic io);
  assign io = 1'b0;
endmodule

module child_b(inout logic io);
  assign io = 1'b1;
endmodule

module top;
  logic c;
  child_a u0(.io(c));
  child_b u1(.io(c));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW323StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW323StructuralGuideline", R"(
module W323_top1(a, b, c, ck, q, z);
  input a, b, ck;
  inout c;             //reports W323 violation for c
  output q, z;
  W323_m1 my_mod1(a, b, c, ck, q);
  W323_m2 my_mod2(a, c, z);
endmodule
module W323_m1(i1,i2,io1,ck,o1);
  input i1, i2, ck;
  inout io1;
  output o1;
  reg o1;

  always@(posedge ck)
     o1 <= #5 i1;
   assign io1 = i2;
endmodule
module W323_m2(i1,io1,o1);
  input i1;
  inout io1;
  output o1;
  reg o1;
   always@(i1)
    o1 <= #5 i1;
   assign io1 = ~i1;
 endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW323StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW323StructuralGuideline", R"(
module W323_top1(a, b, c, ck, q, z);
  input a, b, ck;
  inout c;             //reports W323 violation for c
  output q, z;
  W323_m1 my_mod1(a, b, c, ck, q);
  W323_m2 my_mod2(a, c, z);
endmodule
module W323_m1(i1,i2,io1,ck,o1);
  input i1, i2, ck;
  inout io1;
  output o1;
  reg o1;
   always@(posedge ck)
     o1 <= #5 i1;
   assign io1 = i2;
endmodule
module W323_m2(i1,io1,o1);
  input i1;
  inout io1;
  output o1;
  reg o1;
 always@(i1)
    o1 <= #5 i1;
  assign io1 = ~i1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW323StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW323StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW323StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW323StructuralGuideline", R"(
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
