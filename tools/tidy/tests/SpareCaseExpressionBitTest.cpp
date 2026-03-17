// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("SpareCaseExpressionBit: violation case 1") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
module test(i1, i2, i3, i4, i5, i6, i7, i8, sel, outt);
input  [3:0] i1, i2, i3, i4, i5, i6, i7, i8;
input  [3:0] sel;
output [3:0] outt;
reg [3:0] outt;
always @(*) begin
case(sel[3:0])  // violation - Redundant case_expression
4'd1 : outt = i1;
4'd2 : outt = i2;
4'd3 : outt = i3;
4'd4 : outt = i4;
4'd5 : outt = i5;
4'd6 : outt = i6;
4'd7 : outt = i7;
4'd8 : outt = i8;
default : outt = 4'h0;
endcase
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SpareCaseExpressionBit: pass case 5") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
module test(i1, i2, i3, i4, i5, i6, i7, i8, sel, outt);
input  [3:0] i1, i2, i3, i4, i5, i6, i7, i8;
input  [3:0] sel;
output [3:0] outt;
reg [3:0] outt1;
always @(*) begin
case(sel[2:0]) // No violation 3-bit case_expression is sufficient
3'd0 : outt1 = i1;
3'd1 : outt1 = i2;
3'd2 : outt1 = i3;
3'd3 : outt1 = i4;
3'd4 : outt1 = i5;
3'd5 : outt1 = i6;
3'd6 : outt1 = i7;
3'd7 : outt1 = i8;
endcase
end
assign outt = sel[3] ? 4'h0 : outt1;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SpareCaseExpressionBit: pass case 1") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("SpareCaseExpressionBit: pass case 2") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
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

TEST_CASE("SpareCaseExpressionBit: pass case 3") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
module top(
    input logic [6:0] opcode,
    output logic y
);
always_comb begin
    y = 1'b0;
    case (opcode)
        7'b0110011: y = 1'b1;
        7'b0010011: y = 1'b1;
        7'b0000011: y = 1'b1;
        7'b0100011: y = 1'b1;
        default: y = 1'b0;
    endcase
end
endmodule
)");
    CHECK(result);
}

TEST_CASE("SpareCaseExpressionBit: pass case 4") {
    auto result = runCheckTest("SpareCaseExpressionBit", R"(
module top(
    input logic [2:0] funct3,
    output logic [3:0] write_enable
);
always_comb begin
    write_enable = 4'b0000;
    case (funct3[1:0])
        2'b00: write_enable = 4'b0001;
        2'b01: write_enable = 4'b0011;
        2'b10: write_enable = 4'b1111;
        default: write_enable = 4'b0000;
    endcase
end
endmodule
)");
    CHECK(result);
}
