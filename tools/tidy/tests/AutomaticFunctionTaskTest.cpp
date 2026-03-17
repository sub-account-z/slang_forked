// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("AutomaticFunctionTask: violation case 1") {
    auto result = runCheckTest("AutomaticFunctionTask", R"(
module top;
    function logic func1(input logic b);
    func1 = ~b;
  endfunction
  logic a, b;
  always @(*) b = func1(a);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AutomaticFunctionTask: violation case 2") {
    auto result = runCheckTest("AutomaticFunctionTask", R"(
module top;
  task tsk1;
        input logic b;
        output logic a;
        a = ~b;
  endtask
  logic c, d;
  always @(*) tsk1(c, d);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AutomaticFunctionTask: violation case 3") {
    auto result = runCheckTest("AutomaticFunctionTask", R"(
interface bus_if;
    task tsk1(output logic y, input logic a);
        y = ~a;
    endtask
endinterface
)");
    CHECK_FALSE(result);
}

TEST_CASE("AutomaticFunctionTask: pass case 1") {
    auto result = runCheckTest("AutomaticFunctionTask", R"(
module m;
    function automatic logic func1(input logic a);
        func1 = ~a;
    endfunction
endmodule
)");
    CHECK(result);
}

TEST_CASE("AutomaticFunctionTask: pass case 2") {
    auto result = runCheckTest("AutomaticFunctionTask", R"(
module automatic child;
    function logic func1(input logic a);
        func1 = ~a;
    endfunction
    task tsk1(output logic y, input logic a);
        y = func1(a);
    endtask
endmodule
)" );
        CHECK(result);
}

TEST_CASE("AutomaticFunctionTask: pass case 3") {
        auto result = runCheckTest("AutomaticFunctionTask", R"(
interface automatic bus_if;
    function logic func1(input logic a);
        func1 = ~a;
    endfunction
endinterface
)" );
    CHECK(result);
}
