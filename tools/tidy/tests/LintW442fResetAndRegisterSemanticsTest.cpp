// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW442fResetAndRegisterSemantics: violation case 1") {
        std::string output;
        auto result = runCheckTest("LintW442fResetAndRegisterSemantics", R"(
module test(q,reset,set);
input reset,set;
output q;
reg q,clk;
always @(posedge clk or negedge reset)
    begin
        if (reset & set)
            q = 0;
    end
endmodule
)", {}, &output);
    CHECK_FALSE(result);
        CHECK(output.find(
                            "Only '==' and '!=' binary operators are allowed in validation of the asynchronous reset/set condition") !=
                    std::string::npos);
}

TEST_CASE("LintW442fResetAndRegisterSemantics: violation case 2") {
    auto result = runCheckTest("LintW442fResetAndRegisterSemantics", R"(
module top(
    input logic clk,
    input logic reset,
    input logic set,
    output logic q
);
    always_ff @(posedge clk or negedge reset) begin
        if (reset < set)
            q <= 1'b0;
        else
            q <= 1'b1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW442fResetAndRegisterSemantics: pass case 1") {
    auto result = runCheckTest("LintW442fResetAndRegisterSemantics", R"(
module top ;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW442fResetAndRegisterSemantics: pass case 2") {
    auto result = runCheckTest("LintW442fResetAndRegisterSemantics", R"(
module top (
    input logic clk,
    input logic reset
);
    logic d;
    logic q;
    always @(posedge reset or negedge clk)   
    begin    
     if (reset )  
         if ( set )     
        q = 1'b0;       
    else        
     q = d;   
      else     
      q = d;   
    end
endmodule
)");
        CHECK(result);
}
