// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("EnumOutOfRangeCast: violation case 1") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);
parameter [2:0] param1 = 3'b101;

reg  [2:0] sig1;
typedef enum logic [2:0]

{ERR = 3'b001, WRN = 3'b010, INFO }
msg_states_primary_t;
msg_states_primary_t stateVar;
always @(posedge clk, negedge rst)
begin
if (rst == 0)
begin
    sig1 = 3'b101;
    stateVar = msg_states_primary_t'(0); // violation
    stateVar = msg_states_primary_t'(sig1);
end
else
begin
    stateVar = msg_states_primary_t'(param1); //violation
    stateVar = msg_states_primary_t'(3'o5);  //violation
    stateVar = msg_states_primary_t'(3'bxxx); //violation
    stateVar = msg_states_primary_t'(3'b010);
    stateVar = msg_states_primary_t'(3'o2);
end
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 2") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);

//INFO = 0, WRN = 1, ERR = 2, NA = 3
typedef enum{INFO, WRN, ERR, NA} msg_state_set1_t;
msg_state_set1_t msg_state_set1;

always @(posedge clk, negedge rst)
begin
if (rst == 0)
   msg_state_set1 = msg_state_set1_t'(4); //violation
    msg_state_set1 = msg_state_set1_t'(2); //No violation
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 3") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);

//RMM1 = 2, RMM2 = 7, RMM3 = 8, RMM4 = 9
typedef enum {RMM1=2, RMM2=7, RMM3, RMM4} msg_state_set2_t;
msg_state_set2_t msg_state_set2;

always @(posedge clk, negedge rst)
begin
if (rst == 0)
    msg_state_set2 = msg_state_set2_t'(3); //violation
        msg_state_set2 = msg_state_set2_t'(7); //No violation
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 4") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);
//BLACKBOX0 = 0, BLACKBOX1 = 1
typedef enum {BLACKBOX[2]} msg_state_set3_t;
msg_state_set3_t msg_state_set3;

always @(posedge clk, negedge rst)
begin
if (rst == 0)
    msg_state_set3 = msg_state_set3_t'(2); //violation

    msg_state_set3 = msg_state_set3_t'(1); //No violation
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 5") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);

//ERR0 = 5, ERR1 = 6, ERR2 = 7
typedef enum {ERR[3]=5} msg_state_set4_t;
msg_state_set4_t msg_state_set4;

always @(posedge clk, negedge rst)
begin
if (rst == 0)
    msg_state_set4 = msg_state_set4_t'(8); //violation

    msg_state_set4 = msg_state_set4_t'(5); //No violation
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 6") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(
input logic rst, clk
);
//WRN3 = 0, WRN4 = 1, WRN5 = 2
typedef enum {WRN[3:5]} msg_state_set5_t;
msg_state_set5_t msg_state_set5;

always @(posedge clk, negedge rst)
begin
if (rst == 0)
    msg_state_set5 = msg_state_set5_t'(4); //violation
    msg_state_set5 = msg_state_set5_t'(2); //No violation
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: violation case 7") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module test(input logic clk);
typedef enum logic [1:0] {IDLE = 2'b00, RUN = 2'b01} state_t;
state_t state;

always_ff @(posedge clk) begin
    state <= state_t'(2'b10);
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("EnumOutOfRangeCast: pass case 1") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module top ;
    logic y;
    logic [7:0] data; assign y = data[7:4];
endmodule
)");
    CHECK(result);
}

TEST_CASE("EnumOutOfRangeCast: pass case 2") {
    auto result = runCheckTest("EnumOutOfRangeCast", R"(
module top ;
    logic y;
    logic [15:0] data; assign y = data[idx +: 8];
endmodule
)");
    CHECK(result);
}
