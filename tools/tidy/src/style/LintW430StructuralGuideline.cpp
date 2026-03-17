// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w430_structural_guideline {

static bool isInitialBlock(const ProceduralBlockSymbol& symbol) {
    return symbol.procedureKind == ProceduralBlockKind::Initial;
}

static void reportInitialBlock(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LintW430StructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isInitialBlock(symbol))
            reportInitialBlock(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w430_structural_guideline

using namespace lint_w430_structural_guideline;

class LintW430StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW430StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW430StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The \"initial\" statement is not synthesizable";
    }
    std::string name() const override { return "LintW430StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The \"initial\" statement is not synthesizable";
    }
};

REGISTER(LintW430StructuralGuideline, LintW430StructuralGuideline, TidyKind::Style)
