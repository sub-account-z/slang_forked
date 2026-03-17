// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NamedPortAssociation: positional connections are rejected") {
    auto result = runCheckTest("NamedPortAssociation", R"(
module child(input logic a, input logic b, output logic y);
endmodule

module top;
    logic a, b, y;
    child u0(a, b, y);
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("NamedPortAssociation: named associations are accepted") {
    auto result = runCheckTest("NamedPortAssociation", R"(
module child(input logic a, input logic b, output logic y);
endmodule

module top;
    logic a, b, y;
    child u0(.a(a), .b(b), .y(y));
endmodule
)" );
    CHECK(result);
}

TEST_CASE("NamedPortAssociation: mixed positional and named connections are rejected") {
    auto result = runCheckTest("NamedPortAssociation", R"(
module child(input logic a, input logic b, output logic y);
endmodule

module top;
    logic a, b, y;
    child u0(a, .b(b), .y(y));
endmodule
)" );
    CHECK_FALSE(result);
}