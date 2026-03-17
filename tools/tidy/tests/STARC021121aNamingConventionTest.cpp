// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021121aNamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021121aNamingConvention", R"(
module m;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021121aNamingConvention: pass case 1") {
    auto result = runCheckTest("STARC021121aNamingConvention", R"(
module top;
endmodule
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021121aNamingConvention: pass case 2") {
    auto result = runCheckTest("STARC021121aNamingConvention", R"(
module module_ctrl;
endmodule
)");
    CHECK(result);
}
