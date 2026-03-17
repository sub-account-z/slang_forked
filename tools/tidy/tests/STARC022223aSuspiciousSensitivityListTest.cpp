// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022223aSuspiciousSensitivityList: violation case 1") {
    auto result = runCheckTest("STARC022223aSuspiciousSensitivityList", R"(
module top;
    logic a;
    logic b;
    logic y;
    always @(posedge a or posedge b)
      y <= a & b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022223aSuspiciousSensitivityList: violation case 2") {
    auto result = runCheckTest("STARC022223aSuspiciousSensitivityList", R"(
module top;
    logic a;
    logic b;
    logic y;
    always @(negedge a or posedge b)
      y <= a | b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022223aSuspiciousSensitivityList: pass case 1") {
    auto result = runCheckTest("STARC022223aSuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always @(a or b) y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC022223aSuspiciousSensitivityList: pass case 2") {
    auto result = runCheckTest("STARC022223aSuspiciousSensitivityList", R"(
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
