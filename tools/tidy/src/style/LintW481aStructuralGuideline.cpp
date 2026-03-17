// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w481a_structural_guideline {

static const Symbol* getStepSymbol(const Expression& expr) {
    if (expr.kind == ExpressionKind::Assignment)
        return expr.as<AssignmentExpression>().left().getSymbolReference();

    if (expr.kind == ExpressionKind::UnaryOp)
        return expr.as<UnaryExpression>().operand().getSymbolReference();

    return nullptr;
}

static const Symbol* getConditionSymbol(const Expression& expr) {
    if (expr.kind == ExpressionKind::BinaryOp)
        return expr.as<BinaryExpression>().left().getSymbolReference();

    return expr.getSymbolReference();
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ForLoopStatement& stmt) {
        if (!stmt.stopExpr)
            return;

        auto* conditionSymbol = getConditionSymbol(*stmt.stopExpr);
        if (!conditionSymbol)
            return;

        for (auto* step : stmt.steps) {
            auto* stepSymbol = step ? getStepSymbol(*step) : nullptr;
            if (!stepSymbol || stepSymbol == conditionSymbol)
                continue;

            diags.add(diag::LintW481aStructuralGuideline, step->sourceRange.start());
            return;
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w481a_structural_guideline

using namespace lint_w481a_structural_guideline;

class LintW481aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW481aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW481aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a for loop uses the same step variable as used in the condition";
    }
    std::string name() const override { return "LintW481aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a for loop uses the same step variable as used in the condition";
    }
};

REGISTER(LintW481aStructuralGuideline, LintW481aStructuralGuideline, TidyKind::Style)
