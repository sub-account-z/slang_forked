// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ChkCarriageReturn: violation case 1") {
    auto result = runCheckTest("ChkCarriageReturn",
                               "module top;\n"
                               "logic a, y;\n"
                               "assign y = a;\n"
                               "endmodule");
    CHECK_FALSE(result);
}

TEST_CASE("ChkCarriageReturn: violation case 2") {
    auto result = runCheckTest("ChkCarriageReturn",
                               "module top;\n"
                               "    logic a, y;\n"
                               "    assign y = a;\n"
                               "    /* keep comment content irrelevant to the rule */\n"
                               "endmodule\n");
    CHECK_FALSE(result);
}

TEST_CASE("ChkCarriageReturn: pass case 1") {
    auto result = runCheckTest("ChkCarriageReturn",
                               "module top;\n"
                               "logic a, y;\n"
                               "assign y = a;\n"
                               "endmodule\n\n");
    CHECK(result);
}

TEST_CASE("ChkCarriageReturn: pass case 2") {
    auto result = runCheckTest("ChkCarriageReturn",
                               "module top;\r\n"
                               "logic a, y;\r\n"
                               "assign y = a;\r\n"
                               "endmodule\r\n\r\n");
    CHECK(result);
}
