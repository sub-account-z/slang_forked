// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/SubroutineSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w293_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        if (symbol.getReturnType().isFloating())
            diags.add(diag::LintW293StructuralGuideline, symbol.location);
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w293_structural_guideline

using namespace lint_w293_structural_guideline;

class LintW293StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW293StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW293StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A function returns a real value, which is unsynthesizable";
    }
    std::string name() const override { return "LintW293StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A function returns a real value, which is unsynthesizable";
    }
};

REGISTER(LintW293StructuralGuideline, LintW293StructuralGuideline, TidyKind::Style)
