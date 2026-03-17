// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022514StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022514StructuralGuideline", R"(
module top;
  logic a, b, c, en1, en2, en3;
  tri bus;
  // tristate bus driven by more than 2 drivers
  assign bus = en1 ? a : 1'bz;
  assign bus = en2 ? b : 1'bz;
  assign bus = en3 ? c : 1'bz;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022514StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022514StructuralGuideline", R"(
module top;
  logic a, en;
  tri bus;
  assign bus = en ? a : 1'bz;
endmodule
)");
    CHECK(result);
}
