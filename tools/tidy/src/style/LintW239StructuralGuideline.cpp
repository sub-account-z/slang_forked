// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w239_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const HierarchicalValueExpression& expr) {
        diags.add(diag::LintW239StructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w239_structural_guideline

using namespace lint_w239_structural_guideline;

class LintW239StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW239StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW239StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports hierarchical references that are not synthesizable";
    }
    std::string name() const override { return "LintW239StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports hierarchical references that are not synthesizable";
    }
};

REGISTER(LintW239StructuralGuideline, LintW239StructuralGuideline, TidyKind::Style)
