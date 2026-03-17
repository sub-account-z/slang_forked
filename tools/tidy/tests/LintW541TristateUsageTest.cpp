// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW541TristateUsage: violation case 1") {
    auto result = runCheckTest("LintW541TristateUsage", R"(
module top ;
    logic enable;
    logic in1;
    wire sig;
    assign sig = enable ? in1 : 1'bz;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW541TristateUsage: violation case 2") {
    auto result = runCheckTest("LintW541TristateUsage", R"(
module top ;
    tri w;
    assign w = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW541TristateUsage: violation case 3") {
    auto result = runCheckTest("LintW541TristateUsage", R"(
module top (
    input logic sel,
    input logic a,
    output logic y
);
    always_comb begin
        if (sel)
            y = a;
        else
            y = 1'bz;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW541TristateUsage: pass case 1") {
    auto result = runCheckTest("LintW541TristateUsage", R"(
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

TEST_CASE("LintW541TristateUsage: pass case 2") {
    auto result = runCheckTest("LintW541TristateUsage", R"(
module top ;
    logic y;
    output logic [7:0] y;
endmodule
)");
    CHECK(result);
}
