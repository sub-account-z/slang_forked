// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NegativeDelayValue: negative continuous assign delays are rejected") {
    auto result = runCheckTest("NegativeDelayValue", R"(
module top(input logic a, output logic y);
    assign #(-1) y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NegativeDelayValue: negative primitive delays are rejected") {
    auto result = runCheckTest("NegativeDelayValue", R"(
module top(input logic a, input logic b, output logic y);
    and #(-2) g1(y, a, b);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NegativeDelayValue: positive delays are accepted") {
    auto result = runCheckTest("NegativeDelayValue", R"(
module top(input logic a, input logic b, output logic y);
    assign #(1) y = a;
    and #(2) g1(y, a, b);
endmodule
)");
    CHECK(result);
}