// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021121bNamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021121bNamingConvention", R"(
module child(input logic a, output logic y);
    assign y = a;
endmodule

module top;
    logic a;
    logic y;
    child U(.a(a), .y(y));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021121bNamingConvention: violation case 2") {
    auto result = runCheckTest("STARC021121bNamingConvention", R"(
module child(input logic a, output logic y);
    assign y = a;
endmodule

module top;
    logic a;
    logic y;
    child U_instance_name_too_long(.a(a), .y(y));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021121bNamingConvention: pass case 1") {
    auto result = runCheckTest("STARC021121bNamingConvention", R"(
module child(input logic a, output logic y);
    assign y = a;
endmodule

module top;
    logic a;
    logic y;
    child U_FF1(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021121bNamingConvention: pass case 2") {
    auto result = runCheckTest("STARC021121bNamingConvention", R"(
module child(input logic a, output logic y);
    assign y = a;
endmodule

module top;
    logic a;
    logic y;
    child U_A1(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
