// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ParameterInSensitivityList: violation case 1") {
    auto result = runCheckTest("ParameterInSensitivityList", R"(
module top ;
    logic a;
    logic y;
    parameter int P = 1; always @(a or P) y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ParameterInSensitivityList: violation case 2") {
    auto result = runCheckTest("ParameterInSensitivityList", R"(
module top ;
    logic grant;
    logic req;
    localparam int DEPTH = 4; always @(req or DEPTH) grant = req;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ParameterInSensitivityList: violation case 3") {
    auto result = runCheckTest("ParameterInSensitivityList", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    parameter bit MODE = 1'b0; always @(clk or MODE) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ParameterInSensitivityList: pass case 1") {
    auto result = runCheckTest("ParameterInSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(*) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ParameterInSensitivityList: pass case 2") {
    auto result = runCheckTest("ParameterInSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}
