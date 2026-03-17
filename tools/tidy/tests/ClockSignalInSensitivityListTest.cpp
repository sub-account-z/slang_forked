// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ClockSignalInSensitivityList: violation case 1") {
    auto result = runCheckTest("ClockSignalInSensitivityList", R"(
module top (
    input logic clk,
    input logic rst
);
    logic d;
    logic q;
    always @(posedge clk or negedge rst or d)
    begin
      if (rst == 1'b0)
        q <= 1'b0;
      else
        q<= d;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ClockSignalInSensitivityList: pass case 1") {
    auto result = runCheckTest("ClockSignalInSensitivityList", R"(
module top (
    input logic clk,
    input logic rst
);
    logic d;
    logic q;
    always @(posedge clk or negedge rst)
    begin
      if (rst == 1'b0)
        q <= 1'b0;
      else
        q <= d;
    end
endmodule
)");
    CHECK(result);
}
