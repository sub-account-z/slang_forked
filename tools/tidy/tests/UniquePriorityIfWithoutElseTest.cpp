// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("UniquePriorityIfWithoutElse: violation case 1") {
  auto result = runCheckTest("UniquePriorityIfWithoutElse", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    unique if (sel == 2'b00) y = 1'b0;  // unique without all cases
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniquePriorityIfWithoutElse: pass case 1") {
  auto result = runCheckTest("UniquePriorityIfWithoutElse", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    unique if (sel == 2'b00) y = 1'b0;
    else if (sel == 2'b01) y = 1'b1;
    else if (sel == 2'b10) y = 1'b0;
    else y = 1'b1;
  end
endmodule
)");
    CHECK(result);
}
