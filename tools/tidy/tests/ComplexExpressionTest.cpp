// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ComplexExpression: violation case 1") {
    auto result = runCheckTest("ComplexExpression", R"(
module top;
  logic a, b, c, d, e, f, y;
  assign y = (a & b) | (c ^ d) & (e | f);  // complex expression
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ComplexExpression: pass case 1") {
    auto result = runCheckTest("ComplexExpression", R"(
module top;
  logic a, b, y;
  assign y = a & b;
endmodule
)");
    CHECK(result);
}
