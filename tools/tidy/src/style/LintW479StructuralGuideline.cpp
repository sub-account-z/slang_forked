// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w479_structural_guideline {

static bool isSelfAssignmentStep(const Expression& expr) {
    if (expr.kind != ExpressionKind::Assignment)
        return false;

    auto& assignment = expr.as<AssignmentExpression>();
    auto* lhs = assignment.left().getSymbolReference();
    auto* rhs = assignment.right().getSymbolReference();
    return lhs && rhs && lhs == rhs;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ForLoopStatement& stmt) {
        for (auto* step : stmt.steps) {
            if (step && isSelfAssignmentStep(*step)) {
                diags.add(diag::LintW479StructuralGuideline, step->sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w479_structural_guideline

using namespace lint_w479_structural_guideline;

class LintW479StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW479StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW479StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Checks if loop step statement variables are not properly incremented or decremented";
    }
    std::string name() const override { return "LintW479StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Checks if loop step statement variables are not properly incremented or decremented";
    }
};

REGISTER(LintW479StructuralGuideline, LintW479StructuralGuideline, TidyKind::Style)
