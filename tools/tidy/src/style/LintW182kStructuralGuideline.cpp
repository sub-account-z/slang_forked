// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/NetType.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w182k_structural_guideline {

static bool isForbiddenTriReg(const NetSymbol& symbol) {
    return symbol.netType.netKind == NetType::TriReg;
}

static void reportTriRegUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LintW182kStructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isForbiddenTriReg(symbol))
            reportTriRegUsage(diags, symbol.location);
    }
};

} // namespace lint_w182k_structural_guideline

using namespace lint_w182k_structural_guideline;

class LintW182kStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW182kStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW182kStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports trireg declarations that are not synthesizable";
    }
    std::string name() const override { return "LintW182kStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports trireg declarations that are not synthesizable";
    }
};

REGISTER(LintW182kStructuralGuideline, LintW182kStructuralGuideline, TidyKind::Style)
