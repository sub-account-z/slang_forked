// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW121NamingConvention: violation case 1") {
    auto result = runCheckTest("LintW121NamingConvention", R"(
module top ;
    `define M1 1
    module test (in1, in2, clk, rst, out1, out2);
      input in1, in2, clk, rst;
      output out1, out2;
      reg out1, out2;
      wire test;
      assign test = rst ? in1 : in2;
      always @( clk)
        begin : P2
          out1 = P1(in1 , rst);
          M1( in1, in2, out2);
        end
      always@(posedge clk)
        begin: block1
          if (rst)
            begin: block1   
           reg out1;
              out1 = P1(in2, rst);
              M1( in1, `M1, out2);
            end
          else
            begin
              out1 = 0;
              out2 = 1;
            end
        end
      task M1;
        input in, sel;
        output out;
        out = in & sel;
    endtask
      function P1;
        input in, sel;
        P1 = in & sel;
      endfunction
    endmodule
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW121NamingConvention: pass case 1") {
    auto result = runCheckTest("LintW121NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW121NamingConvention: pass case 2") {
    auto result = runCheckTest("LintW121NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
