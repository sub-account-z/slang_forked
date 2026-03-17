// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NonConstReset: violation case 1") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk
);
    logic a;
    logic b;
    logic q;
    always @(posedge clk or posedge a)
      begin
        if(b)
          q<=data1;
        else if(a == 1'b0)
          q<=data2; // this is asynchronous condition and                   the first condition is synchronous
        else
          q<=data3;
      end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstReset: violation case 2") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk
);
    logic a;
    logic b;
    logic q;
    always @(posedge clk or posedge a)
      begin
        if(a)
          q<=data1;
        else if(b == 1'b0)
          q<=data2; // this is synchronous condition and
                        the first condition is asynchronous
        else
          q<=data3;
      end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstReset: violation case 3") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk
);
    logic a;
    logic b;
    logic q;
    always @(posedge clk or posedge a or negedge b)
      begin
        if(a)
          q<=data1;   
     else if(b == 1'b0)
          q<=data2; // this is asynchronous condition and
                        the first condition is also
                        asynchronous
        else
          q<=data3;
      end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstReset: violation case 4") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic rst_n
);
    logic d;
    always@(posedge clk_ff or negedge rst_n)
          begin : pro_ff2
            if (data_width == 1'b0)
    q_q <= y_q ;  //No violation, synchronous condition
            else if(rst_n == 1'b1)
    q_q <= z_q; //Violation,asynchronous condition
            else if(rst_n == 1'b0)
    q_q <= d; //Violation, asynchronous condition
            else if (data_width == 1'b1)
    q_q <= y_q ; //No violation, synchronous condition
            else if(rst_n == 1'b1)
    q_q <= d; //Violation, asynchronous condition
            else
              q_q <= d;
          end // block: ff2
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstReset: violation case 5") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk,
    input logic rst_n,
    input logic d,
    output logic q
);
    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            q <= d;
        else
            q <= 1'b0;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstReset: pass case 1") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NonConstReset: pass case 2") {
    auto result = runCheckTest("NonConstReset", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
