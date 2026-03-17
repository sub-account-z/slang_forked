// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW415TristateUsage: violation case 1") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top ;
    logic a;
    logic y;
    assign y = a ? 1'bz : 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415TristateUsage: violation case 2") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top;
    tri y;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415TristateUsage: violation case 3") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top;
    logic [7:0] bus;
    logic [7:0] data;
    logic sel;
    assign bus = sel ? data : 'bz;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415TristateUsage: pass case 1") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    wire y;
    assign y = sel ? a : b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW415TristateUsage: pass case 2") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top ;
    tri y;
    assign y = 1'bz;
    assign y = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415TristateUsage: pass case 3") {
    auto result = runCheckTest("LintW415TristateUsage", R"(
module top;
    logic a;
    logic b;
    logic y;
    assign y = a | b;
endmodule
)");
    CHECK(result);
}
