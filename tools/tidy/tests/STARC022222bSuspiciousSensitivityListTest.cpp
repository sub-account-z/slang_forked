// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022222bSuspiciousSensitivityList: violation case 1") {
    auto result = runCheckTest("STARC022222bSuspiciousSensitivityList", R"(
module top (
    input logic clk,
    input logic rst
);
    logic a;
    logic d;
    logic q;
    always @(posedge clk or posedge rst or a) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022222bSuspiciousSensitivityList: violation case 2") {
    auto result = runCheckTest("STARC022222bSuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic c;
    logic y;
    always @(a or b or c) y = a & b; // c unused
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022222bSuspiciousSensitivityList: violation case 3") {
    auto result = runCheckTest("STARC022222bSuspiciousSensitivityList", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic enable;
    logic q;
    always @(posedge clk or negedge rst_n or enable) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022222bSuspiciousSensitivityList: pass case 1") {
    auto result = runCheckTest("STARC022222bSuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC022222bSuspiciousSensitivityList: pass case 2") {
    auto result = runCheckTest("STARC022222bSuspiciousSensitivityList", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}
