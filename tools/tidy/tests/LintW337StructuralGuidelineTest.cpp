// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW337StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW337StructuralGuideline", R"(
module top;
   reg source;
   reg dest;
   reg clk;
   reg sel;
   reg out;


always @(posedge clk)
   case (sel)
      out          :    dest <=source;
      1            :    dest <=source;
      8'b11110000    :    dest <=source;
      8'b1111xxxx    :    dest <=source;  
    8'b1111zzzz    :    dest <=source;  
    8'b1111????    :    dest <=source;
      0.1            :    dest <=source; 
   default         :    dest <=source;
   endcase

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW337StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW337StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW337StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW337StructuralGuideline", R"(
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
