// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW191UnusedFunction: violation case 1") {
    auto result = runCheckTest("LintW191UnusedFunction", R"(
module top;
  function automatic logic reduce_or(input logic [4:0] net);
    reduce_or = |net;
  endfunction
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("LintW191UnusedFunction: violation case 2") {
    auto result = runCheckTest("LintW191UnusedFunction", R"(
module top;
  function automatic int f(input int a);
    return a + 1;
  endfunction
  task automatic do_work;
  endtask
  initial do_work();
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("LintW191UnusedFunction: pass case 1") {
    auto result = runCheckTest("LintW191UnusedFunction", R"(
module top;
  function automatic logic reduce_or(input logic [4:0] net);
    reduce_or = |net;
  endfunction
  logic [4:0] net;
  logic y;
  assign y = reduce_or(net);
endmodule
)" );
    CHECK(result);
}

TEST_CASE("LintW191UnusedFunction: pass case 2") {
    auto result = runCheckTest("LintW191UnusedFunction", R"(
module top;
  task automatic do_work;
  endtask
  initial do_work();
endmodule
)" );
    CHECK(result);
}
