// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021315bResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("STARC021315bResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst_n
);
    // synopsys async_set_reset "rst_n"
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021315bResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("STARC021315bResetAndRegisterSemantics", R"(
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

TEST_CASE("STARC021315bResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("STARC021315bResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst_n
);
    // synopsys sync_set_reset "rst_n"
    logic d;
    logic q;
    always_ff @(posedge clk) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}
