// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("BadimplicitSM4: violation case 1") {
    auto result = runCheckTest("BadimplicitSM4", R"(
module top;
reg q, d, clk;
always
  begin
    @(posedge clk or negedge clk) q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BadimplicitSM4: violation case 2") {
    auto result = runCheckTest("BadimplicitSM4", R"(
module top ;
    logic a;
    always
      begin
        @(posedge a or negedge a) out1 <= in1;
        @(negedge a) out2 <= in1;
      end
    endmodule
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BadimplicitSM4: pass case 1") {
    auto result = runCheckTest("BadimplicitSM4", R"(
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

TEST_CASE("BadimplicitSM4: pass case 2") {
    auto result = runCheckTest("BadimplicitSM4", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
