// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("TristateUsage: violation case 1") {
    auto result = runCheckTest("TristateUsage", R"(
module top ;
    tri w;
    assign w = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("TristateUsage: violation case 2") {
    auto result = runCheckTest("TristateUsage", R"(
module top ;
    wire w;
    assign w = 1'bz;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("TristateUsage: pass case 1") {
    auto result = runCheckTest("TristateUsage", R"(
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

TEST_CASE("TristateUsage: pass case 2") {
    auto result = runCheckTest("TristateUsage", R"(
module top ;
    logic y;
    output logic [7:0] y;
endmodule
)");
    CHECK(result);
}
