// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW189LexicalAndPragmaStyle: violation case 1") {
    auto result = runCheckTest("LintW189LexicalAndPragmaStyle", R"(
module test1(outp);
    output reg outp;

    reg [3:0] inp;
    reg [1:0] sel;

//synopsys translate_off   
 initial inp=3'b000;
//synopsys translate_off    
initial begin
    sel=2'b00;
end
//synopsys translate_on
  always @(sel,inp)
      case(sel)
        2'b00 :outp = inp[0];
        2'b01 :outp = inp[1];
        2'b10 :outp = inp[2];
        2'b11 :outp = inp[3];
        default:
           outp = 1;
       endcase

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW189LexicalAndPragmaStyle: pass case 1") {
    auto result = runCheckTest("LintW189LexicalAndPragmaStyle", R"(
module top ;
    // aligned spaces only
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW189LexicalAndPragmaStyle: pass case 2") {
    auto result = runCheckTest("LintW189LexicalAndPragmaStyle", R"(
module top ;
    /* intent comment without tool pragma */
endmodule
)");
    CHECK(result);
}
