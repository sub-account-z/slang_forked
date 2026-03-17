// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoLatchesOnDesign: Design with latch") {
    auto result = runCheckTest("NoLatchesOnDesign", R"(
module top (
    input logic a,
    output logic b
);
    always_latch begin
        a <= b;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoLatchesOnDesign: Design without latch") {
    auto result = runCheckTest("NoLatchesOnDesign", R"(
module top (
    input logic a,
    output logic b
);
    always_comb begin
        a = b;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("NoLatchesOnDesign: Inferred latch from incomplete always_comb") {
    auto result = runCheckTest("NoLatchesOnDesign", R"(
module top (
    input logic a,
    input logic en,
    output logic b
);
    always_comb begin
        if (en)
            b = a;
    end
endmodule
)");
    CHECK_FALSE(result);
}
