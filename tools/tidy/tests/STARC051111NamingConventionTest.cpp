// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC051111NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC051111NamingConvention", R"(
module top;
endmodule
)", "/tmp/starc051111_violation_case1_foo.sv");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051111NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC051111NamingConvention", R"(
module alpha;
endmodule

module beta;
endmodule
)", "/tmp/starc051111_violation_case2_alpha.sv");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051111NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC051111NamingConvention", R"(
module top;
endmodule
)", "/tmp/starc051111_violation_case3_top.txt");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051111NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC051111NamingConvention", R"(
module top;
endmodule
)", "/tmp/starc051111_pass_case1_top.sv");
    CHECK(result);
}

TEST_CASE("STARC051111NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC051111NamingConvention", R"(
module top;
endmodule
)", "/tmp/starc051111_pass_case2_top.v");
    CHECK(result);
}
