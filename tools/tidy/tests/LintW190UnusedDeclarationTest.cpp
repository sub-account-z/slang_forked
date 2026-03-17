// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW190UnusedDeclaration: violation case 1") {
    auto result = runCheckTest("LintW190UnusedDeclaration", R"(
module top;
  task automatic do_work;
  endtask
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW190UnusedDeclaration: pass case 1") {
    auto result = runCheckTest("LintW190UnusedDeclaration", R"(
module top;
  task automatic do_work;
  endtask

  initial do_work();
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW190UnusedDeclaration: pass case 2") {
    auto result = runCheckTest("LintW190UnusedDeclaration", R"(
module top;
  function automatic logic reduce_or(input logic [4:0] net);
    reduce_or = |net;
  endfunction
endmodule
)");
    CHECK(result);
}
