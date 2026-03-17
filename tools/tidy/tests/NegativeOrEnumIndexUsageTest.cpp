// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NegativeOrEnumIndexUsage: negative constant indices are rejected") {
    auto result = runCheckTest("NegativeOrEnumIndexUsage", R"(
module top;
    logic [7:0] data;
    logic y;
    assign y = data[-1];
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("NegativeOrEnumIndexUsage: enum-typed indices are rejected") {
    auto result = runCheckTest("NegativeOrEnumIndexUsage", R"(
module top;
    typedef enum int {IDX0 = 0, IDX1 = 1} idx_t;
    logic [7:0] data;
    idx_t idx;
    logic y;
    assign y = data[idx];
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("NegativeOrEnumIndexUsage: integer indices are accepted") {
    auto result = runCheckTest("NegativeOrEnumIndexUsage", R"(
module top;
    logic [7:0] data;
    int idx;
    logic y;
    assign y = data[idx];
endmodule
)" );
    CHECK(result);
}