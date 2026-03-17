// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW167OutputPortSanity: violation case 1") {
    auto result = runCheckTest("LintW167OutputPortSanity", R"(
module top ;
    Module <module-name> has no ports
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW167OutputPortSanity: violation case 2") {
    auto result = runCheckTest("LintW167OutputPortSanity", R"(
module top ;
    Module has no input/output ports
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW167OutputPortSanity: pass case 1") {
    auto result = runCheckTest("LintW167OutputPortSanity", R"(
module m(input logic a, output logic y); endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW167OutputPortSanity: pass case 2") {
    auto result = runCheckTest("LintW167OutputPortSanity", R"(
module m(input logic [7:0] a, output logic [7:0] y); endmodule
)");
    CHECK(result);
}
