// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("Readclock: violation case 1") {
    auto result = runCheckTest("Readclock", R"(
module top (
    input logic clk,
    input logic d,
    output logic q
);
    always @ (posedge clk)
      if (clk)
        q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("Readclock: violation case 2") {
    auto result = runCheckTest("Readclock", R"(
module top (
    input logic clk,
    input logic d,
    output logic q
);
    always@ (posedge clk)
      if(clk == 1'b1)
        q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("Readclock: pass case 1") {
    auto result = runCheckTest("Readclock", R"(
module top (
    input logic clk_i,
    input logic rst_ni
);
    logic d;
    logic q;
    always_ff @(posedge clk_i or negedge rst_ni) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("Readclock: pass case 2") {
    auto result = runCheckTest("Readclock", R"(
module top ;
    logic d;
    logic gated_d;
    logic clk_en; assign gated_d = clk_en ? d : '0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("Readclock: pass case 3") {
    auto result = runCheckTest("Readclock", R"(
module top (
    input logic clk,
    input logic rst_n,
    input logic d,
    output logic q
);
    always @ (posedge clk or negedge rst_n)
      if (!rst_n)
        q <= '0;
      else
        q <= d;
endmodule
)");
    CHECK(result);
}
