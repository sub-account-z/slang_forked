// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC2112StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function logic my_func(input logic a, input logic b);
    if (a)
      my_func = b;
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC2112StructuralGuideline: violation case 2") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function logic [1:0] my_func(input logic sel);
    case (sel)
      1'b0: my_func = 2'b01;
      default: ;
    endcase
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC2112StructuralGuideline: violation case 3") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function logic my_func(input logic sel);
    begin
      while (sel == 1'b0)
        my_func = 1'b1;
    end
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC2112StructuralGuideline: violation case 4") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function logic my_func(input logic a, input logic b);
    if (a)
      my_func = b;
    else if (b)
      my_func = 1'b0;
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC2112StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function logic my_func(input logic a, input logic b);
    if (a)
      my_func = b;
    else
      my_func = 1'b0;
  endfunction
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC2112StructuralGuideline: pass case 2 void function") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  function void my_func(input logic a);
    if (a)
      return;
  endfunction
endmodule
)"
    );
    CHECK(result);
}

TEST_CASE("STARC2112StructuralGuideline: pass case 3 task") {
    auto result = runCheckTest("STARC2112StructuralGuideline", R"(
module top;
  task automatic my_task(input logic a, output logic b);
    if (a)
      b = 1'b1;
  endtask
endmodule
)"
    );
    CHECK(result);
}
