// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoWriteToInputPort: continuous assignments to inputs are rejected") {
    auto result = runCheckTest("NoWriteToInputPort", R"(
module top(input logic a, output logic y);
    assign a = y;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoWriteToInputPort: procedural assignments to inputs are rejected") {
    auto result = runCheckTest("NoWriteToInputPort", R"(
module top(input logic a, output logic y);
    always_comb a = y;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoWriteToInputPort: writing outputs is accepted") {
    auto result = runCheckTest("NoWriteToInputPort", R"(
module top(input logic a, output logic y);
    assign y = a;
endmodule
)");
    CHECK(result);
}