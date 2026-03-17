// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DisallowTimeArr: violation case 1") {
    auto result = runCheckTest("DisallowTimeArr", R"(
module top;
  time t_arr [0:3];  // array of time
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DisallowTimeArr: pass case 1") {
    auto result = runCheckTest("DisallowTimeArr", R"(
module top;
  time t;
endmodule
)");
    CHECK(result);
}
