// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021436ResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(negedge clk or negedge rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021436ResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic q;
    always_ff @(negedge clk or posedge rst_n) if (rst_n) q <= '0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021436ResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(negedge clk) if (!rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021436ResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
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

TEST_CASE("STARC021436ResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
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

TEST_CASE("STARC021436ResetAndRegisterSemantics: pass case 3 with async negedge reset") {
    auto result = runCheckTest("STARC021436ResetAndRegisterSemantics", R"(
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
