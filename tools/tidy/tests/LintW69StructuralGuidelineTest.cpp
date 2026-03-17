// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW69StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW69StructuralGuideline", R"(
module top(
  input logic [1:0] sel,
  input logic in1, in2,
  input logic [3:0] mem,
  output logic [3:0] out
);
    always @(*) begin
      case(sel)
        2'b00 : out[0] = in1 || mem[0];
        2'b01 : out[1] = in1 && mem[1];
        2'b11 : out[2] = in2 && mem[3];
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW69StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW69StructuralGuideline", R"(
module mod(
  input logic [1:0] sel,
  output logic [3:0] o1, o2, o4
);
  logic [3:0] mem [0:3];

  always @(sel) begin
    case(sel)
      2'b00 : o1 = mem[0];
      2'b01 : o2 = mem[1];
      2'b11 : o4 = mem[3];
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW69StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW69StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW69StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW69StructuralGuideline", R"(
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
