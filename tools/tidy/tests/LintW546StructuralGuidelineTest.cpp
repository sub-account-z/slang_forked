// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW546StructuralGuideline: violation case 1") {
    std::string output;
    auto result = runCheckTest("LintW546StructuralGuideline",
                               R"(module dup;
endmodule
module dup;  // duplicate design unit
endmodule
)",
                               "dup.sv", {}, &output);
    CHECK_FALSE(result);
    CHECK(output.find("Duplicate design unit 'dup'") != std::string::npos);
    CHECK(output.find("previously declared in file 'dup.sv' at line no '1'") !=
          std::string::npos);
}

TEST_CASE("LintW546StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW546StructuralGuideline", R"(
module unique_a;
endmodule
module unique_b;
endmodule
)");
    CHECK(result);
}
