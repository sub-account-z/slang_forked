// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoBitArray: violation case 1") {
    auto result = runCheckTest("NoBitArray", R"(
module top;
  wire [0:0] one_pin_bus;  // one-pin bus
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoBitArray: pass case 1") {
    auto result = runCheckTest("NoBitArray", R"(
module top;
  wire [7:0] data_bus;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NoBitArray: pass case 2") {
    auto result = runCheckTest("NoBitArray", R"(
module top;
  logic scalar_sig;
endmodule
)");
    CHECK(result);
}
