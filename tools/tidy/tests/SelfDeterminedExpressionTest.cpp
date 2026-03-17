// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("SelfDeterminedExpression: violation case 1") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module top;
    logic [1:0] a;
    logic [1:0] b;
    logic y;
    always_comb y = (a * b) << 1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SelfDeterminedExpression: violation case 2") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module top;
    logic [1:0] a1, a2;
    logic [2:0] out3;
    assign out3 = (a1 + a2) << 2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SelfDeterminedExpression: violation case 3") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module test();
    logic [1:0] l1;
    logic [1:0] l2;
    logic [1:0] l3;
    always_comb l3 = (l1 - l2) << 2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SelfDeterminedExpression: pass case 3") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module test();
    logic [1:0] l1;
    logic [1:0] l2;
    logic [2:0] l3;
    always_comb l3 = (l1 * l2) << 1;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SelfDeterminedExpression: violation case 5") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module top;
    logic [1:0] a;
    logic [1:0] b;
    logic [2:0] y;
    assign y = (a + b) << 3;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SelfDeterminedExpression: violation case 6") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module top;
    logic [1:0] a;
    logic [1:0] b;
    logic [2:0] y;
    assign y = (a - b) << 2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SelfDeterminedExpression: pass case 1") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("SelfDeterminedExpression: pass case 2") {
    auto result = runCheckTest("SelfDeterminedExpression", R"(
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
