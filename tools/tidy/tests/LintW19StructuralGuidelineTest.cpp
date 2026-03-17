// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW19StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW19StructuralGuideline", R"(
module operator(clk1,out1);

  input clk1;
  output out1;
  reg out1;

  always @(posedge clk1) begin
    out1 = 1'b101; //(Constant 1'b101 will be truncated)
    if(out1 == 2'b0101)//Constant 2'b0101 will be truncated )
      begin
      end
  end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW19StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW19StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW19StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW19StructuralGuideline", R"(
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
