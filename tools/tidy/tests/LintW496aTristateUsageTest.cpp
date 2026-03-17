// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW496aTristateUsage: violation case 1") {
    auto result = runCheckTest("LintW496aTristateUsage", R"(
module top;
    logic sel;
    logic y;
    always_comb begin
        if (sel == 1'bz)
            y = 1'b0;
        else
            y = 1'b1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW496aTristateUsage: violation case 2") {
    auto result = runCheckTest("LintW496aTristateUsage", R"(
module top;
    logic sel;
    logic y;
    always_comb begin
        if (1'bz != sel)
            y = 1'b0;
        else
            y = 1'b1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW496aTristateUsage: violation case 3") {
    auto result = runCheckTest("LintW496aTristateUsage", R"(
module top;
    logic sel;
    logic y;
    always_comb begin
        if (sel === 1'bz)
            y = 1'b0;
        else
            y = 1'b1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW496aTristateUsage: pass case 1") {
    auto result = runCheckTest("LintW496aTristateUsage", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    assign y = sel ? a : b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW496aTristateUsage: pass case 2") {
    auto result = runCheckTest("LintW496aTristateUsage", R"(
module top ;
    logic y;
    output logic [7:0] y;
endmodule
)");
    CHECK(result);
}
