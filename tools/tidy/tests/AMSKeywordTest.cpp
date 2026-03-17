// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("AMSKeyword: violation case 1") {
    auto result = runCheckTest("AMSKeyword", R"(
module top;
  wreal sig;  // Verilog-AMS keyword
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AMSKeyword: pass case 1") {
    auto result = runCheckTest("AMSKeyword", R"(
module top;
  real sig;
endmodule
)");
    CHECK(result);
}
