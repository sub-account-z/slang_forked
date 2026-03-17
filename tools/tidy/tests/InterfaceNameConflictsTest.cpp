// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("InterfaceNameConflicts: violation case 1") {
    auto result = runCheckTest("InterfaceNameConflicts", R"(
interface foo_if;
    logic sig;
endinterface

module top;
    foo_if somename();
    logic somename_sig;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceNameConflicts: violation case 2") {
    auto result = runCheckTest("InterfaceNameConflicts", R"(
interface foo_if;
    logic ready;
endinterface

module top(
    input logic bus_ready
);
    foo_if bus();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceNameConflicts: pass case 1") {
    auto result = runCheckTest("InterfaceNameConflicts", R"(
interface foo_if;
    logic sig;
endinterface

module top;
    foo_if somename();
    logic sig_local;
endmodule
)");
    CHECK(result);
}

TEST_CASE("InterfaceNameConflicts: pass case 2") {
    auto result = runCheckTest("InterfaceNameConflicts", R"(
interface foo_if;
    logic ready;
endinterface

module top(
    input logic bus_valid
);
    foo_if bus();
endmodule
)");
    CHECK(result);
}
