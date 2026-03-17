// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("AssignmentToOneBit: violation case 1") {
    auto result = runCheckTest("AssignmentToOneBit", R"(
module top(in1, out1);
  input in1;
  output [2:0] out1;

  reg [2:0] out1;

  wire o1;

  assign o1 = 0;

  always@( in1 )
    begin
      out1[2:2] = 1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AssignmentToOneBit: pass case 1") {
    auto result = runCheckTest("AssignmentToOneBit", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("AssignmentToOneBit: pass case 2") {
    auto result = runCheckTest("AssignmentToOneBit", R"(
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
