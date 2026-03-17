// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("CheckSwappedIndex: violation case 1") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [5:0][1:0] sub_in,
output logic [1:0][5:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [1:0][5:0] mod_in,
output logic [1:0][5:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: violation case 2") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [7:0][3:0] sub_in,
output logic [7:0][3:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [3:0][7:0] mod_in,
output logic [7:0][3:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: violation case 3") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [2:0][4:0] sub_in,
output logic [2:0][4:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [4:0][2:0] mod_in,
output logic [2:0][4:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: violation case 4") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [1:0][3:0] sub_in,
output logic [1:0][3:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [3:0][1:0] mod_in,
output logic [1:0][3:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: violation case 5") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [1:0][2:0][3:0] sub_in,
output logic [1:0][2:0][3:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [3:0][2:0][1:0] mod_in,
output logic [1:0][2:0][3:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: violation case 6") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [4:0][6:0] sub_in,
output logic [4:0][6:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [6:0][4:0] mod_in,
output logic [4:0][6:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSwappedIndex: pass case 1") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [5:0][1:0] sub_in,
output logic [1:0][5:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [5:0][1:0] mod_in,
output logic [1:0][5:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK(result);
}

TEST_CASE("CheckSwappedIndex: pass case 2") {
    auto result = runCheckTest("CheckSwappedIndex", R"(
module sub(
input logic [5:0][1:0] sub_in,
output logic [1:0][5:0] sub_out
);
assign sub_out = sub_in;
endmodule

module test(
input logic [3:0][5:0] mod_in,
output logic [1:0][5:0] mod_out
);
sub inst(.sub_in(mod_in), .sub_out(mod_out));
endmodule
)");
    CHECK(result);
}
