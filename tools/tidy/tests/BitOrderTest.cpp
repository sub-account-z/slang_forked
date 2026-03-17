// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("BitOrder: violation case 1") {
    auto result = runCheckTest("BitOrder", R"(
module top;
    logic [7:0] mem [255:0];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BitOrder: violation case 2") {
    auto result = runCheckTest("BitOrder", R"(
module top;
    logic [0:4] vec1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("BitOrder: pass case 1") {
    auto result = runCheckTest("BitOrder", R"(
module top;
    logic [4:0] vec1;
    logic [7:0] mem [0:15];
endmodule
)");
    CHECK(result);
}

TEST_CASE("BitOrder: pass case 2") {
    auto result = runCheckTest("BitOrder", R"(
module top;
    logic [3:0][7:0] packed_ok;
    logic [7:0] unpacked_ok [0:3];
endmodule
)");
    CHECK(result);
}
