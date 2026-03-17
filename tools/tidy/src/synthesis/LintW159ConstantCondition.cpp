// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/LoopStatements.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w159_constant_condition {

static bool isLiteralConstant(const Expression& expr) {
    return expr.kind == ExpressionKind::IntegerLiteral ||
           expr.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ConditionalStatement& stmt) {
        for (auto& condition : stmt.conditions) {
            if (isLiteralConstant(*condition.expr)) {
                diags.add(diag::LintW159ConstantCondition, condition.expr->sourceRange.start());
                return;
            }
        }
    }

    void handle(const WhileLoopStatement& stmt) {
        if (isLiteralConstant(stmt.cond))
            diags.add(diag::LintW159ConstantCondition, stmt.cond.sourceRange.start());
    }

    void handle(const BinaryExpression& expr) {
        if ((expr.op == BinaryOperator::LogicalAnd || expr.op == BinaryOperator::LogicalOr) &&
            (isLiteralConstant(expr.left()) || isLiteralConstant(expr.right()))) {
            diags.add(diag::LintW159ConstantCondition, expr.sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w159_constant_condition

using namespace lint_w159_constant_condition;

class LintW159ConstantCondition : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW159ConstantCondition(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW159ConstantCondition; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Condition contains a constant expression";
    }
    std::string name() const override { return "LintW159ConstantCondition"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Condition contains a constant expression";
    }
};

REGISTER(LintW159ConstantCondition, LintW159ConstantCondition, TidyKind::Synthesis)
