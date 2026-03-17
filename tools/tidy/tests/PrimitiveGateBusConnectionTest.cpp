// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("PrimitiveGateBusConnection: bus inputs on primitive gates are rejected") {
    auto result = runCheckTest("PrimitiveGateBusConnection", R"(
module top(input logic [1:0] a, input logic b, output logic y);
    and g1(y, a, b);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PrimitiveGateBusConnection: bus outputs on primitive gates are rejected") {
    auto result = runCheckTest("PrimitiveGateBusConnection", R"(
module top(input logic a, input logic b, output logic [1:0] y);
    xor g1(y, a, b);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PrimitiveGateBusConnection: scalar primitive gate connections are accepted") {
    auto result = runCheckTest("PrimitiveGateBusConnection", R"(
module top(input logic [1:0] a, input logic b, output logic y);
    and g1(y, a[0], b);
endmodule
)");
    CHECK(result);
}