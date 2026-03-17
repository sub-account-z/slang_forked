// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("InvalidEdgeSignalUsage: violation case 1") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module test(clk, clk2, reset, enable, aa, bb, rr, qq1) ;
input clk, clk2, reset, enable;
input aa, bb;
output reg rr, qq1;
wire tt, pp;
always @(posedge clk or negedge reset)
begin
if (!reset)
rr = 0;
else
rr = !aa & reset; // violation Scenario 1
qq1 = !bb & clk;  // violation Scenario 1
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InvalidEdgeSignalUsage: violation case 2") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module test(clk, clk2, reset, enable, aa, bb, rr, qq1);

input clk, clk2, reset, enable;
input aa, bb;
output reg rr, qq1;
wire tt, pp;
integer i;

always @(posedge clk or negedge reset)
begin
if(!reset)
qq1 = 1'b0;
else if(enable)
for(i = 0 ; i < clk ; i = 1+1) begin  // violation Scenario 2

rr = aa & reset; // violation  Scenario 1
end

end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InvalidEdgeSignalUsage: violation case 3") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module test(clk, clk2, reset, enable, aa, bb, rr, qq1);
input clk, clk2, reset, enable;
input aa, bb;
output reg rr, qq1;
wire tt, pp;

always @(posedge clk or negedge reset)
begin
if(!reset)
qq1 = 1'b0;
else if(enable)
case(clk)  // violation Scenario 2
1'b0 : rr <= 1'b1 ;
1'b1 : rr <= 1'b0  ;
endcase
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InvalidEdgeSignalUsage: violation case 4") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module test(clk, clk2, reset, enable, aa, bb, rr, qq1) ;
input clk, clk2, reset, enable;
input aa, bb;
output reg rr, qq1;
wire tt, pp;
always @(posedge clk or negedge reset)
begin
if (!reset)
rr = 0;
else
rr = clk ? aa : bb;
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InvalidEdgeSignalUsage: violation case 5") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module test(clk, clk2, reset, enable, aa, bb, rr, qq1);
input clk, clk2, reset, enable;
input aa, bb;
output reg[3:0] rr;
output reg[3:0] qq1;
wire tt, pp;
always @(posedge clk or negedge reset)
begin
if(!reset)
qq1 = 1'b0;
else if(enable)
qq1[0] = rr[clk];  // violation Scenario 3
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InvalidEdgeSignalUsage: pass case 1") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("InvalidEdgeSignalUsage: pass case 2") {
    auto result = runCheckTest("InvalidEdgeSignalUsage", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
