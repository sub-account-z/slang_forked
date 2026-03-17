// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoOutputPort: violation case 1") {
    auto result = runCheckTest("NoOutputPort", R"(
module top(input logic a); // No output port
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoOutputPort: violation case 2") {
    auto result = runCheckTest("NoOutputPort", R"(
module mod(input in, in1); //Violation
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoOutputPort: violation case 3") {
    auto result = runCheckTest("NoOutputPort", R"(
module test(input logic in1, input logic in2);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoOutputPort: pass case 1") {
    auto result = runCheckTest("NoOutputPort", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("NoOutputPort: pass case 2") {
    auto result = runCheckTest("NoOutputPort", R"(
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
