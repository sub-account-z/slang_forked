// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w129_structural_guideline {

static bool referencesVariableDelay(const Expression& expr) {
    bool found = false;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& value) {
        auto* symbol = value.getSymbolReference();
        if (!symbol)
            return;

        if (VariableSymbol::isKind(symbol->kind) || symbol->kind == SymbolKind::Net)
            found = true;
    }));
    return found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const DelayControl& control) {
        if (referencesVariableDelay(control.expr))
            diags.add(diag::LintW129StructuralGuideline, control.sourceRange.start());
    }

    void handle(const Delay3Control& control) {
        if (referencesVariableDelay(control.expr1) ||
            (control.expr2 && referencesVariableDelay(*control.expr2)) ||
            (control.expr3 && referencesVariableDelay(*control.expr3))) {
            diags.add(diag::LintW129StructuralGuideline, control.sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w129_structural_guideline

using namespace lint_w129_structural_guideline;

class LintW129StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW129StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW129StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Variable delay values should be avoided";
    }
    std::string name() const override { return "LintW129StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Variable delay values should be avoided";
    }
};

REGISTER(LintW129StructuralGuideline, LintW129StructuralGuideline, TidyKind::Style)
