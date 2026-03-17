// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW336LBlockingAssignmentToLatchOutput: violation case 1") {
    auto result = runCheckTest("LintW336LBlockingAssignmentToLatchOutput", R"(
module top (enable, data, out);
  input enable, data;
  output out;

  reg q;

  always @(enable or data)
    begin
      if (enable)
        q = data;
    end

  assign out = q;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW336LBlockingAssignmentToLatchOutput: violation case 2") {
    auto result = runCheckTest("LintW336LBlockingAssignmentToLatchOutput", R"(
module top ;
    logic en;
    logic d;
    logic q;
    always_latch if (en) q = d;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("LintW336LBlockingAssignmentToLatchOutput: pass case 1") {
    auto result = runCheckTest("LintW336LBlockingAssignmentToLatchOutput", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW336LBlockingAssignmentToLatchOutput: pass case 2") {
    auto result = runCheckTest("LintW336LBlockingAssignmentToLatchOutput", R"(
module top ;
    logic en;
    logic d;
    logic q;
    always @(*) if (en) q <= d;
endmodule
)");
    CHECK(result);
}
