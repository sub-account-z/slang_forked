// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW110ExplicitPortConnectionStyle: violation case 1") {
    auto result = runCheckTest("LintW110ExplicitPortConnectionStyle", R"(
module lower(
        input logic [2:0] i1,
        input logic [2:0] i2,
        output logic o1,
        output logic o2
);
    assign o1 = ^i1;
    assign o2 = ^i2;
endmodule

module top;
    logic in1, in2;
    logic out1, out2;

    lower l1(.i1(in1), .i2(in2), .o1(out1), .o2(out2));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW110ExplicitPortConnectionStyle: pass case 1") {
    auto result = runCheckTest("LintW110ExplicitPortConnectionStyle", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic b;
    logic y;
    child u0(.a(a), .b(b), .y(y));
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW110ExplicitPortConnectionStyle: pass case 2") {
    auto result = runCheckTest("LintW110ExplicitPortConnectionStyle", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top (
    input logic clk_i,
    input logic rst_ni
);
    logic q;
    logic q_o;
    child u1(.clk_i(clk_i), .rst_ni(rst_ni), .q_o(q));
endmodule
)");
    CHECK(result);
}
