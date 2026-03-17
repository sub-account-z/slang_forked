// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DisallowCaseZ: violation case 1") {
    auto result = runCheckTest("DisallowCaseZ", R"(
module top(in, out);
  input  [7:0] in;
  output out;

mod1 mod1(in, out);

endmodule

module mod1 (in, out);

  input [7:0] in;
  output out;

  reg out;

  always begin

casez(in)   
   8'b00001xx0 : out=1;
      8'b1xxx00xx : out=0;
      8'b00000000 : out=1;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DisallowCaseZ: pass case 1") {
    auto result = runCheckTest("DisallowCaseZ", R"(
module top ;
    logic y;
    assign y = 1'b0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("DisallowCaseZ: pass case 2") {
    auto result = runCheckTest("DisallowCaseZ", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    unique case (sel) 2'b10: y = a; 2'b11: y = b; endcase
endmodule
)");
    CHECK(result);
}
