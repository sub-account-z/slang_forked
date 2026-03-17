// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW395ResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset,
    input logic rst,
    input logic in1, input logic in2,
    output logic t
);
    always @(posedge clk, posedge reset, posedge rst)
     begin
            if (reset)
                t <= 1'b0;
            else if (rst)
                t <= 1'b0;
            else
                t <= in1 & in2;
        end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW395ResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic rst1,
    input logic rst2,
    input logic in1, input logic in2,
    output logic t
);
    always @(posedge clk, posedge rst1, posedge rst2)
     begin
            if (rst1)
                t <= 1'b0;
            else if (rst2)
                t <= 1'b0;
            else if(clk)
                t <= in1 & in2;
        end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW395ResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic set_n,
    input logic rst_n,
    input logic d,
    output logic q
);
    always @(posedge clk, negedge set_n, negedge rst_n)
     begin
            if (!rst_n)
                q <= 1'b0;
            else if (!set_n)
                q <= 1'b1;
            else
                q <= d;
        end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW395ResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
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

TEST_CASE("LintW395ResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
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

TEST_CASE("LintW395ResetAndRegisterSemantics: pass case 3") {
    auto result = runCheckTest("LintW395ResetAndRegisterSemantics", R"(
module top (
    input logic clk1,
    input logic clk2,
    input logic clk3,
    input logic d,
    output logic q
);
    always @(posedge clk1 or posedge clk2 or posedge clk3)
        q <= d;
endmodule
)");
    CHECK(result);
}
