// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW263StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module test(in, out, sel, data);
  input [3:0] in, data, sel;
  output [3:0]out;
  reg [3:0]out;

  parameter [3:0]S = 23;
  parameter [2:0]P = 10;
  parameter [15:0]Q = 16'h1101;
  parameter R = 2;

  always @(in or sel)
    begin
      case (sel)
        S : out = 4'b0000;
        P : out = 4'b0000;
        Q : out = 4'b0001;
        R : out = 4'b0011;
        in: out = 4'b0011;
        4'b1010 : out = 4'b0011;
        3'b110 : out = 4'b0011;
        default out = 0;
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module mod(sel,o1,o2,o3,o4,clk);
input clk;
input [1:0] sel;
output [3:0] o1, o2, o3, o4;
reg [3:0] o1, o2, o3, o4;
reg [3:0] mem[0:3];

always@(sel)
  begin
    case(sel)
      2'b00 : o1 = mem[0];
      2'b01 : o2 = mem[1] ;
      1'b1 : o4 = mem[3];
      default : o4 = mem[2];
    endcase
  end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module top;
    logic [2:0] a, b;
    logic sel;
    logic out;
    always_comb begin
      case (sel)
        (a[2:0]+b[2:0]): out = 1'b1;
        default: out = 1'b0;
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module top;
    logic [2:0] a, b, a1, b1;
    logic sel;
    logic out;
    always_comb begin
      case (sel)
        (a[2:0]*b[2:0]): out = 1'b1;
        (a1[2:0]*b1[2]): out = 1'b0;
        default: out = 1'b0;
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module top;
    logic [2:0] a;
    logic [2:0] b;
    logic sel;
    logic out;
    always_comb begin
      case (sel)
        (a[2:0]/b[2]): out = 1'b0;
        default: out = 1'b0;
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 6") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module top;
    logic [2:0] a;
    logic sel;
    logic out;
    always_comb begin
      case (sel)
        {1'b0, a[2:0]}: out = 1'b1;
        {1'b1, a[2:0]}: out = 1'b0;
        default: out = 1'b0;
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 7") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module top(input clk);
wire     [7:0] pState;
wire     in1,in2;
reg      out;

parameter   ASTATE = 4;
parameter   BSTATE = 512;

    always @ (posedge clk) begin
        case (pState)
        ASTATE : out = in1;
        BSTATE : out = in2;
        endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: violation case 8") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module test(in, out, sel, data);
input [2:0] in, data, sel;
output [3:0]out;
reg [3:0]out;
always @(in or sel)
begin
case (sel)
4'd3 : out = 4'b0011;
3'b110 : out = 4'b0011;
default out = 0;
endcase
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW263StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW263StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW263StructuralGuideline", R"(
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
