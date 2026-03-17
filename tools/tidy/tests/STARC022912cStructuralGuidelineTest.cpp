// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022912cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022912cStructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i++) begin
      out[i] = 1'b0;
      i = i + 1;  // modifying loop variable inside body
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022912cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022912cStructuralGuideline", R"(
module top;
  logic [7:0] out;
  always_comb begin
    for (int i = 0; i < 8; i++)
      out[i] = 1'b0;
  end
endmodule
)");
    CHECK(result);
}
