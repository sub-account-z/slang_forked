// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoBusPartClock: violation case 1") {
    auto result = runCheckTest("NoBusPartClock", R"(
module top ;
    logic in1;
    logic out1;
    logic [7:0] clk;
    always @ (posedge clk[0])
        out1 <= in1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoBusPartClock: pass case 1") {
    auto result = runCheckTest("NoBusPartClock", R"(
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

TEST_CASE("NoBusPartClock: pass case 2") {
    auto result = runCheckTest("NoBusPartClock", R"(
module top ;
    logic d;
    logic gated_d;
    logic clk_en; assign gated_d = clk_en ? d : '0;
endmodule
)");
    CHECK(result);
}
