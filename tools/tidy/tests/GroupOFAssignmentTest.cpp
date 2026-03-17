// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("GroupOFAssignment: violation case 1") {
    auto result = runCheckTest("GroupOFAssignment", R"(
module top;
  logic a, b, c;
  always_comb begin
    a = b = c;  // C-like group assignment
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("GroupOFAssignment: pass case 1") {
    auto result = runCheckTest("GroupOFAssignment", R"(
module top;
  logic a, b, c;
  always_comb begin
    b = c;
    a = b;
  end
endmodule
)");
    CHECK(result);
}
