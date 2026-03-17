// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ChkUndefinedMacro: violation case 1") {
    auto result = runCheckTest("ChkUndefinedMacro", R"(
`undef NEVER_DEFINED
module top;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ChkUndefinedMacro: pass case 1") {
    auto result = runCheckTest("ChkUndefinedMacro", R"(
`define MY_MACRO 1
`undef MY_MACRO
module top;
endmodule
)");
    CHECK(result);
}
