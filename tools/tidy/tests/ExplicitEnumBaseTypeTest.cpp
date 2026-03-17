// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ExplicitEnumBaseType: enums without explicit base are rejected") {
    auto result = runCheckTest("ExplicitEnumBaseType", R"(
module top;
    typedef enum {IDLE, BUSY} state_t;
    state_t state;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("ExplicitEnumBaseType: enums with non-logic base are rejected") {
    auto result = runCheckTest("ExplicitEnumBaseType", R"(
module top;
    typedef enum int unsigned {IDLE, BUSY} state_t;
    state_t state;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("ExplicitEnumBaseType: enums with explicit sized logic base are accepted") {
    auto result = runCheckTest("ExplicitEnumBaseType", R"(
module top;
    typedef enum logic [1:0] {IDLE, BUSY, DONE} state_t;
    state_t state;
endmodule
)" );
    CHECK(result);
}