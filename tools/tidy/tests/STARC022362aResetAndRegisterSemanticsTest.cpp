// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022362aResetAndRegisterSemantics: violation case 1") {
    auto result = runCheckTest("STARC022362aResetAndRegisterSemantics", R"(
module top(input logic clk, input logic rst1_n, input logic rst2_n, input logic d, output logic q);
        always @(posedge clk or negedge rst1_n or negedge rst2_n)
            if (!rst1_n || !rst2_n)
                q <= '0;
            else
                q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362aResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("STARC022362aResetAndRegisterSemantics", R"(
module top(input logic clk, input logic rst1_n, input logic rst2_n, input logic data, output logic q);
        always @(posedge clk or negedge rst1_n or negedge rst2_n)
      begin
                if (!rst1_n || !rst2_n)
                    q = 0;
        else
                    q = data;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362aResetAndRegisterSemantics: violation case 3") {
    auto result = runCheckTest("STARC022362aResetAndRegisterSemantics", R"(
module top(input logic clk, input logic set_n, input logic rst_n, input logic d, output logic q);
        always @(posedge clk or negedge set_n or negedge rst_n)
            if (!set_n || !rst_n)
                q <= '0;
            else
                q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022362aResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("STARC022362aResetAndRegisterSemantics", R"(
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

TEST_CASE("STARC022362aResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("STARC022362aResetAndRegisterSemantics", R"(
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
