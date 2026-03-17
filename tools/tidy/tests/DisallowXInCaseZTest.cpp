// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DisallowXInCaseZ: violation case 1") {
    auto result = runCheckTest("DisallowXInCaseZ", R"(
module mod1 (in, out);
  input [1:0] in;
  output out;
  reg out;
   always@( in )
    begin
     casez ( in )
      2'b0x : out=1;
      2'bx0 : out=0;
      2'b01 : out=1;
      default: out=0;
     endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DisallowXInCaseZ: pass case 1") {
    auto result = runCheckTest("DisallowXInCaseZ", R"(
module top ;
    logic y;
    assign y = 1'b0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("DisallowXInCaseZ: pass case 2") {
    auto result = runCheckTest("DisallowXInCaseZ", R"(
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
