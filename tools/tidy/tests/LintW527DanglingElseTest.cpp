// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW527DanglingElse: violation case 1") {
    auto result = runCheckTest("LintW527DanglingElse", R"(
module top ;
    logic a;
    logic b;
    logic c;
    logic d;
    logic y;
    always_comb
        if (a)
            if (b)
                y = c;
        else
            y = d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW527DanglingElse: pass case 1") {
    auto result = runCheckTest("LintW527DanglingElse", R"(
module top ;
    logic a;
    logic b;
    logic c;
    logic d;
    logic y;
    always_comb begin
        if (a) begin
            if (b)
                y = c;
        end
        else begin
            y = d;
        end
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW527DanglingElse: pass case 2") {
    auto result = runCheckTest("LintW527DanglingElse", R"(
module top ;
    logic a;
    logic b;
    logic c;
    logic d;
    logic y;
    always_comb begin
        if (a)
            if (b)
                y = c;
            else
                y = d;
    end
endmodule
)");
    CHECK(result);
}
