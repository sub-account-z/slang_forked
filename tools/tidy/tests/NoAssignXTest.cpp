// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoAssignX: violation case 1") {
    auto result = runCheckTest("NoAssignX", R"(
module top ;
    always@( sel1) begin
      out1 <= 4'bxxxx;  
    case (sel1)
        2'b00 : out1 <= in1 && in2;
        2'b01 : out1 <= in1 || in2;
        2'b10 : out1 <= in1 & in2;
        2'b11 : out1 <= in1 | in2;
        default :
           out1 <= 4'bxxxx; 
     endcase
      case (sel1)
        2'b00 : out2 <= in1 && in2;
        default :
          out3 <= 4'bxxxx;  
    endcase
      end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoAssignX: violation case 2") {
    auto result = runCheckTest("NoAssignX", R"(
module test(out,wire1);
output out,wire1;
wire wire1;
assign out = 1'bx;
assign wire1 = 2'b1x;
`define supply0 2'bxx
wire [1:0] wire2 = `supply0;
assign wire3 = `supply0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoAssignX: violation case 3") {
    auto result = runCheckTest("NoAssignX", R"(
module test (
input [1:0] State,
output reg [3:0] NextState,
output reg z
);
always @(State) begin
case (State)
2'b00 : NextState = 2'b00;
2'b01 : NextState = 2'bXX; //violation
default : NextState = 2'bXX; //violation with default case reason
endcase
end
assign z = 1'bx; //violation
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoAssignX: violation case 4") {
    auto result = runCheckTest("NoAssignX", R"(
module top;
    logic [1:0] data;
    assign data = 2'bx1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoAssignX: pass case 1") {
    auto result = runCheckTest("NoAssignX", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("NoAssignX: pass case 2") {
    auto result = runCheckTest("NoAssignX", R"(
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
