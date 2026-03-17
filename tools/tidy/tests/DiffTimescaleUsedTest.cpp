// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DiffTimescaleUsed: violation case 1") {
    auto result = runCheckTest("DiffTimescaleUsed", R"(
`timescale 1ns / 100ps
module top(input logic a, input logic b, output logic c);
    lower inst (.a(a), .b(b), .c(c));
endmodule

`timescale 1ns / 10ps
module lower (input logic a, input logic b, output logic c);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DiffTimescaleUsed: violation case 2") {
    auto result = runCheckTest("DiffTimescaleUsed", R"(
module a;
endmodule

`timescale 1s/1ms
module b;
endmodule

`timescale 1s/1ms
module c;
endmodule

`timescale 100ns/1ns // Violation by default and when report_all_diff_timescale is set
module d;
endmodule

`timescale 100ms/1ms  // Violation by default and when report_all_diff_timescale is set
module e;
endmodule

`timescale 100ns/1ns // Violation ONLY when report_all_diff_timescale is set
module f;
endmodule

`timescale 100ms/1ms // Violation ONLY when report_all_diff_timescale is set
module g;
endmodule

`timescale 1ms/1ns// Violation by default and when report_all_diff_timescale is set
module h;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DiffTimescaleUsed: pass case 1") {
    auto result = runCheckTest("DiffTimescaleUsed", R"(
module top ;
    // aligned spaces only
endmodule
)");
    CHECK(result);
}

TEST_CASE("DiffTimescaleUsed: pass case 2") {
    auto result = runCheckTest("DiffTimescaleUsed", R"(
module top ;
    /* intent comment without tool directive */
endmodule
)");
    CHECK(result);
}
