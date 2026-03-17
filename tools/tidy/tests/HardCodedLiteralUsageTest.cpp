// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("HardCodedLiteralUsage: violation case 1") {
    auto result = runCheckTest("HardCodedLiteralUsage", R"(
module Top(clk, regA, regB, sig0, sig1);
  input clk;
  input regA, regB;
  output sig0, sig1;
  reg sig0, sig1;

   always @(clk)
    begin
     if (regA)
      sig0 = 1'b0;
       else
        sig0 = 1;
    end

   always @(clk)
    begin
     if (regB)
      sig1 = 3'b111;
       else
sig1 = 3'b101; 
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("HardCodedLiteralUsage: pass case 1") {
    auto result = runCheckTest("HardCodedLiteralUsage", R"(
module top ;
    logic a;
    logic y;
    assign y = a ? 1'b1 : 1'b0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("HardCodedLiteralUsage: pass case 2") {
    auto result = runCheckTest("HardCodedLiteralUsage", R"(
module top ;
    logic a;
    logic y;
    assign y = a == '0;
endmodule
)");
    CHECK(result);
}
