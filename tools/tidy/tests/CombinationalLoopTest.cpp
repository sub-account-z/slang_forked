// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("CombinationalLoop: violation case 1") {
    auto result = runCheckTest("CombinationalLoop", R"(
module m0 (in1, out);
  input [3:0] in1;
  output [7:0] out;
  wire a;
   assign a = ~in1[2];
assign out[3] = a;
   assign in1[2] = ~out[3];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CombinationalLoop: pass case 1") {
    auto result = runCheckTest("CombinationalLoop", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("CombinationalLoop: pass case 2") {
    auto result = runCheckTest("CombinationalLoop", R"(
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
