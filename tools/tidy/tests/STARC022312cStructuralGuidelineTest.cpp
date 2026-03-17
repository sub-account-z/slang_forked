// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022312cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022312cStructuralGuideline", R"(
primitive udp_latch(q, d, en);
  output q;
  reg q;
  input d, en;
  table
    1 1 : ? : 1;
    0 1 : ? : 0;
    ? 0 : ? : -;
  endtable
endprimitive

module top;
    logic d, en, q;
    udp_latch u_udp(q, d, en);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022312cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022312cStructuralGuideline", R"(
module top;
  logic d, en, q;
  always_latch
    if (en) q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC022312cStructuralGuideline: pass case 2") {
    auto result = runCheckTest("STARC022312cStructuralGuideline", R"(
primitive udp_and(y, a, b);
  output y;
  input a, b;
  table
    0 ? : 0;
    ? 0 : 0;
    1 1 : 1;
  endtable
endprimitive

module top;
  logic a, b, y;
  udp_and u_udp(y, a, b);
endmodule
)");
    CHECK(result);
}
