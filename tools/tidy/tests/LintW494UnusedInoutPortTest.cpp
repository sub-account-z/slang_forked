// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW494UnusedInoutPort: violation case 1") {
    auto result = runCheckTest("LintW494UnusedInoutPort", R"(
module top (
    inout wire pad,
    input logic en,
    input logic d
);
    logic q;
    always_comb q = en & d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW494UnusedInoutPort: pass case 1") {
    auto result = runCheckTest("LintW494UnusedInoutPort", R"(
module top (
    inout wire pad,
    input logic en,
    input logic d
);
    assign pad = en ? d : 1'b0;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW494UnusedInoutPort: pass case 2") {
    auto result = runCheckTest("LintW494UnusedInoutPort", R"(
module top (
    inout wire [3:0] pad,
    input logic sel
);
    logic y;
    always_comb y = pad[0] ^ sel;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW494UnusedInoutPort: pass case 3") {
    auto result = runCheckTest("LintW494UnusedInoutPort", R"(
module top (
    inout wire pad,
    input logic clk,
    input logic d
);
    always_ff @(posedge clk)
        if (pad)
            ;
endmodule
)" );
    CHECK(result);
}
