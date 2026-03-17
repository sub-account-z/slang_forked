// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW398StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW398StructuralGuideline", R"(
module top;
    logic [2:0] choice;
    logic [7:0] y;
    always_comb begin
        casex (choice)
            3'b100: y = 8'h01;
            3'b10?: y = 8'h02;
            default: y = 8'h00;
        endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW398StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW398StructuralGuideline", R"(
module test(a, b, c, o1);
  input [3:0]c;
  input [3:0]a;
  input [1:0]b;
  output [3:0]o1;
  reg [3:0]o1;
 always@(c or b)
  begin
    case(b)
      2'b00 : o1 = a || c;
      2'b01 : o1 = a & c;
      2'b00 : o1 = a | c;     //violation by default
          c : o1 = a ^ b;
      2'b11 : o1 = a ^ c;
c : o1 = a || b;    //violation when strict is set    default : o1 = 0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW398StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW398StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW398StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW398StructuralGuideline", R"(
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
