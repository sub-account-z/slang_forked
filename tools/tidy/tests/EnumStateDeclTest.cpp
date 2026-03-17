// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("EnumStateDecl: violation case 1") {
    auto result = runCheckTest("EnumStateDecl", R"(
module top;
  reg [1:0] state;
  parameter IDLE = 2'd0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumStateDecl: violation case 2") {
    auto result = runCheckTest("EnumStateDecl", R"(
module fsm_example(clk, reset, c, valid);
  input clk, reset, c;
  output valid;

  reg [2:0] state;
  parameter p1 [3:0] ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumStateDecl: pass case 1") {
    auto result = runCheckTest("EnumStateDecl", R"(
module top;
  parameter IDLE = 2'd0;
  parameter BUSY = 2'd1;
  reg [1:0] state;
endmodule
)");
    CHECK(result);
}

TEST_CASE("EnumStateDecl: pass case 2") {
    auto result = runCheckTest("EnumStateDecl", R"(
module fsm_example;
  parameter ST_IDLE = 3'd0;
  parameter ST_RUN = 3'd1;
  parameter ST_DONE = 3'd2;
  reg [2:0] state;
endmodule
)");
    CHECK(result);
}
