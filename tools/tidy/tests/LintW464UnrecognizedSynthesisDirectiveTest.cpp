// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW464UnrecognizedSynthesisDirective: violation case 1") {
    auto result = runCheckTest("LintW464UnrecognizedSynthesisDirective", R"(
module W464_mod1(inp, outp, sel);
  input [3:0] inp;
  input [1:0] sel;
  output outp;
  reg outp;

  always @(sel)
  begin
//synopsys my_directive          //VIOLATION
    case(sel)
      2'b00 : outp = inp[0];
      2'b01 : outp = inp[1];
      2'b10 : outp = inp[2];
      2'b11 : outp = inp[3];
    endcase
  end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW464UnrecognizedSynthesisDirective: pass case 1") {
    auto result = runCheckTest("LintW464UnrecognizedSynthesisDirective", R"(
module top ;
    logic y;
    logic used_sig; assign y = used_sig;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW464UnrecognizedSynthesisDirective: pass case 2") {
    auto result = runCheckTest("LintW464UnrecognizedSynthesisDirective", R"(
module top ;
    //synopsys translate_off
    logic y;
    assign y = 1'b0;
    //synopsys translate_on
endmodule
)");
    CHECK(result);
}
