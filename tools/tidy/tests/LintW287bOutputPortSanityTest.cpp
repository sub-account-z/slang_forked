// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW287bOutputPortSanity: violation case 1") {
    auto result = runCheckTest("LintW287bOutputPortSanity", R"(
module top ;
    Instance output port'<port-name>' is not connected
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW287bOutputPortSanity: violation case 2") {
    auto result = runCheckTest("LintW287bOutputPortSanity", R"(
module top ;
    Instance output '<sig-name>' not used. [Elaborated Module Name: <module-name>]
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW287bOutputPortSanity: violation case 3") {
    auto result = runCheckTest("LintW287bOutputPortSanity", R"(
module top(out1,in1,in2);
input in1,in2;
output out1;
my_and ma1 (in1,in2,);
endmodule
module my_and(
	input in1,in2,
	output out1 );
assign out1 = in1 & in2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW287bOutputPortSanity: pass case 1") {
    auto result = runCheckTest("LintW287bOutputPortSanity", R"(
module m(input logic a, output logic y); endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW287bOutputPortSanity: pass case 2") {
    auto result = runCheckTest("LintW287bOutputPortSanity", R"(
module m(input logic [7:0] a, output logic [7:0] y); endmodule
)");
    CHECK(result);
}
