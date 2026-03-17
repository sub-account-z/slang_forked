// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("MemConflict: violation case 1") {
    auto result = runCheckTest("MemConflict", R"(
module top(input logic clk_a, input logic clk_b, input logic [31:0] in_a, input logic [31:0] in_b,
           input logic addr_a, input logic addr_b);
    logic [31:0] mem[0:3];

    always @(posedge clk_a)
        mem[addr_a] <= in_a;

    always @(posedge clk_b)
        mem[addr_b] <= in_b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("MemConflict: violation case 2") {
    auto result = runCheckTest("MemConflict", R"(
module test(in, addr2, addr1);
  input [31:0] in;
  input addr1, addr2;

  reg [31 : 0] mem[12 : 0];

 always @(in or addr1)
    mem[addr1] = in;

  always @(in or addr2)
    mem[addr2] = ~in;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("MemConflict: violation case 3") {
    auto result = runCheckTest("MemConflict", R"(
module top(input logic a, input logic b, input logic [7:0] din0, input logic [7:0] din1);
    reg [7:0] mem[0:1];

    always @(a)
        mem[0] = din0;

    always @(b)
        mem[1] = din1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("MemConflict: pass case 1") {
    auto result = runCheckTest("MemConflict", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("MemConflict: pass case 2") {
    auto result = runCheckTest("MemConflict", R"(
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
