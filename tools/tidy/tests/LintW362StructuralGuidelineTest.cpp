// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW362StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top(q,clk, d,reset);
input  clk,d,reset;
output  q;
reg q;
reg [3:0] a;
reg [7:0] b;
reg [1:0]data;

always @(posedge clk)
begin
if (data == reset)    //violation 
   a <=17;
else
    b =  8'hbb;
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module test (clk);
  input clk;

  reg [3:0] a;
  reg [7:0] b;
  reg [2:0] data;

  always @(posedge clk)
    begin
      if (data <= (a[1] + b[2]))
        a <= 17;
      else
        b <= 8'hbb;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top ;
    reg signed [9:0] data;
    always@(*)
    if (data == 'sh300) ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top(input clk);
reg [6:0]a;
reg [2:0] data;
always @(posedge clk)
begin
for(data =1;data <= 8'hAA; data++)
        a <= 17;
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top(input clk);
reg [3:0] a, b, data;
integer i1;
int i2;

always @(posedge clk)
begin
if (data == i1)
   a <= 17;
else if(data == i2)
   b =  8'hbb;
end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: violation case 6") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top(input clk);
reg [3:0] a, b, data;
integer i1;
int i2;
parameter P1 = 119;
parameter P2 = 2;

always @(posedge clk)
begin
if (data == P1)     //violation with CHECK_STATIC_VALUE  
 a <= 17;
else if(data == P2) //violation with CHECK_STATIC_VALUE and STRICT
   b =  8'hbb;
if (data == 10'd119)  //violation with CHECK_STATIC_VALUE  
 a <= 17;
else if(data == 2'b10)//violation with CHECK_STATIC_VALUE and STRICT
   b =  8'hbb;
if (data == 'd119)    //violation with CHECK_STATIC_VALUE   
a <= 17;
else if(data == 'b10)
   b =  8'hbb;
if (data == 119)  //violation with CHECK_STATIC_VALUE and STRICT
   a <= 17;
else if(data == 2)
   b =  8'hbb;
end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW362StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW362StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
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

TEST_CASE("LintW362StructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top;
    logic [4:0] rs1_addr;
    logic [31:0] rs1_data;
    logic [31:0] registers [1:31];

    assign rs1_data = (rs1_addr == 5'b0) ? 32'b0 : registers[rs1_addr];
endmodule
")");
    CHECK(result);
}

TEST_CASE("LintW362StructuralGuideline: pass case 4") {
    auto result = runCheckTest("LintW362StructuralGuideline", R"(
module top;
    logic [31:0] alu_result;
    logic zero;

    assign zero = (alu_result == 32'b0);
endmodule
")");
    CHECK(result);
}
