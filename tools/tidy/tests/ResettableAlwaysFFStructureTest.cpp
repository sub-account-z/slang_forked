// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ResettableAlwaysFFStructure: violation case 1") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ResettableAlwaysFFStructure: violation case 2") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
module top (
    input logic clk,
    input logic rst_n,
    input logic arst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!arst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ResettableAlwaysFFStructure: violation case 3") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk) if (!rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ResettableAlwaysFFStructure: pass case 1") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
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

TEST_CASE("ResettableAlwaysFFStructure: pass case 2") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
module top (
    input logic clk,
    input logic en
);
    logic d;
    logic q;
    always_ff @(posedge clk) if (en) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ResettableAlwaysFFStructure: pass case 3 with begin end") {
    auto result = runCheckTest("ResettableAlwaysFFStructure", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            q <= '0;
        else
            q <= d;
    end
endmodule
)");
    CHECK(result);
}
