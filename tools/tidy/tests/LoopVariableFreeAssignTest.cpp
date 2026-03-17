// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LoopVariableFreeAssign: violation case 1") {
    auto result = runCheckTest("LoopVariableFreeAssign", R"(
module test( in1 , in2 , out1 , out2 );

parameter NUM = 3;
input in1;
input [NUM-1:0][NUM-1:0]in2;

output [NUM-1:0][NUM-1:0][NUM-1:0]out1;
output [NUM-1:0][NUM-1:0]out2;

genvar i, j , k;
generate
for(i=0; i<NUM; i=i+1) begin
for(j=0; j<NUM; j=j+1) begin
for(k=0; k<NUM; k=k+1) begin

    assign out1[i][j][k] = in1; //no violation
end
  end

  for(k=0; k<NUM; k=k+1) begin
  assign out2[i][k]    = in2[i][k]; //no violation
end

  end
  endgenerate
  endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LoopVariableFreeAssign: violation case 2") {
    auto result = runCheckTest("LoopVariableFreeAssign", R"(
module test( in1 , in2 , in3 , out1 , out2 , out3 );

parameter NUM = 3;
input in1;
input [NUM-1:0][NUM-1:0]in2;
input [NUM-1:0][NUM-1:0][NUM-1:0]in3;

output reg [NUM-1:0][NUM-1:0][NUM-1:0]out1;
output reg [NUM-1:0][NUM-1:0]out2;
output reg [NUM-1:0][NUM-1:0]out3;

genvar i, j , k;
generate
for(i=0; i<NUM; i=i+1) begin:L1
for(j=0; j<NUM; j=j+1) begin:L2
for(k=0; k<NUM; k=k+1) begin:L3
always @(*) begin

out1[i][j][k] =  in1; //no violation
out2[i][k]    =  in2[i][k]; // violation 
 if( in3[i][j][k] )
    out3[i][k]    <= in1; // violation
end
  end
  end
end
endgenerate

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LoopVariableFreeAssign: violation case 3") {
        auto result = runCheckTest("LoopVariableFreeAssign", R"(
module test;
parameter NUM = 3;
input logic [NUM-1:0][NUM-1:0] in1;
output logic [NUM-1:0] out1;

genvar i, j;
generate
for (i = 0; i < NUM; i = i + 1) begin : L1
    for (j = 0; j < NUM; j = j + 1) begin : L2
        always @(*) begin
            out1[i] = in1[i][j];
        end
    end
end
endgenerate
endmodule
)");
        CHECK_FALSE(result);
}

TEST_CASE("LoopVariableFreeAssign: pass case 1") {
    auto result = runCheckTest("LoopVariableFreeAssign", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LoopVariableFreeAssign: pass case 2") {
    auto result = runCheckTest("LoopVariableFreeAssign", R"(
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

TEST_CASE("LoopVariableFreeAssign: pass case 3") {
        auto result = runCheckTest("LoopVariableFreeAssign", R"(
module test;
parameter NUM = 3;
input logic [NUM-1:0][NUM-1:0][NUM-1:0] in3;
output logic [NUM-1:0][NUM-1:0][NUM-1:0] out1;

genvar i, j, k;
generate
for (i = 0; i < NUM; i = i + 1) begin : L1
    for (j = 0; j < NUM; j = j + 1) begin : L2
        for (k = 0; k < NUM; k = k + 1) begin : L3
            always @(*) begin
                out1[i][j][k] = in3[i][j][k];
            end
        end
    end
end
endgenerate
endmodule
)");
        CHECK(result);
}
