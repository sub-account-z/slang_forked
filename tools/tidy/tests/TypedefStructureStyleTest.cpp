// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("TypedefStructureStyle: inline struct declarations are rejected") {
    auto result = runCheckTest("TypedefStructureStyle", R"(
module top;
    struct packed { logic [3:0] a; logic [3:0] b; } payload;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("TypedefStructureStyle: inline union declarations are rejected") {
    auto result = runCheckTest("TypedefStructureStyle", R"(
module top;
    union packed { logic [7:0] a; logic [7:0] b; } data_u;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("TypedefStructureStyle: typedef-wrapped struct declarations are accepted") {
    auto result = runCheckTest("TypedefStructureStyle", R"(
module top;
    typedef struct packed { logic [3:0] a; logic [3:0] b; } payload_t;
    payload_t payload;
endmodule
)" );
    CHECK(result);
}