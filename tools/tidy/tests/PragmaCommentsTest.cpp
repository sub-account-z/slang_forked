// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("PragmaComments: violation case 1") {
    auto result = runCheckTest("PragmaComments", R"(
module top ;
    // pragma: module name
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PragmaComments: pass case 1") {
    auto result = runCheckTest("PragmaComments", R"(
module top ;
    // aligned spaces only
endmodule
)");
    CHECK(result);
}

TEST_CASE("PragmaComments: pass case 2") {
    auto result = runCheckTest("PragmaComments", R"(
module top ;
    /* intent comment without tool directive */
endmodule
)");
    CHECK(result);
}
