// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021143NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021143NamingConvention", R"(
module alpha #(parameter int WIDTH = 8) ();
endmodule

module beta #(parameter int WIDTH = 16) ();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021143NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC021143NamingConvention", R"(
module alpha #(parameter int WIDTH_A = 8) ();
endmodule

module beta #(parameter int WIDTH_B = 16) ();
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021143NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC021143NamingConvention", R"(
module alpha #(parameter int WIDTH = 8, parameter int DEPTH = 4) ();
endmodule

module beta #(parameter int SIZE = 16) ();
endmodule
)");
    CHECK(result);
}
