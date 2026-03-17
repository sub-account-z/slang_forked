// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w294_structural_guideline {

static bool isUnsynthesizableReal(const VariableSymbol& symbol) {
    return symbol.getType().isFloating();
}

static void reportRealUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LintW294StructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isUnsynthesizableReal(symbol))
            reportRealUsage(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w294_structural_guideline

using namespace lint_w294_structural_guideline;

class LintW294StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW294StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW294StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports real variables that are unsynthesizable";
    }
    std::string name() const override { return "LintW294StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports real variables that are unsynthesizable";
    }
};

REGISTER(LintW294StructuralGuideline, LintW294StructuralGuideline, TidyKind::Style)
