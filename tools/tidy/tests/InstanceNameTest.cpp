// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("InstanceName: violation case 1") {
    auto result = runCheckTest("InstanceName", R"(
module Flop_one(input logic clk, input logic din, input logic res_X, output logic qout);
endmodule

module Flop_two(input logic clk, input logic din, input logic res_X, output logic qout);
endmodule

module InstName_mod2(input logic in1, input logic in2, input logic clk, output logic q1, output logic q2);
  logic reset;
  Flop_one U__FF1(.clk(clk), .din(in1), .res_X(reset), .qout(q1));
  Flop_two bad_inst(.clk(clk), .din(in2), .res_X(reset), .qout(q2));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InstanceName: pass case 1") {
    auto result = runCheckTest("InstanceName", R"(
module Flop_one(input logic clk, input logic din, input logic res_X, output logic qout);
endmodule

module top(input logic clk_i, input logic d_i, output logic q_o);
    logic rst_ni;
    Flop_one U_FF1(.clk(clk_i), .din(d_i), .res_X(rst_ni), .qout(q_o));
endmodule
)");
    CHECK(result);
}

TEST_CASE("InstanceName: pass case 2") {
    auto result = runCheckTest("InstanceName", R"(
module child(input logic a, output logic y);
    assign y = a;
endmodule

module top ;
    logic a;
    logic y;
    child U_A(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
