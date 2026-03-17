// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace complex_expression {

static int expressionComplexity(const Expression& expr) {
    switch (expr.kind) {
        case ExpressionKind::BinaryOp: {
            auto& binary = expr.as<BinaryExpression>();
            return 1 + expressionComplexity(binary.left()) + expressionComplexity(binary.right());
        }
        case ExpressionKind::UnaryOp:
            return expressionComplexity(expr.as<UnaryExpression>().operand());
        case ExpressionKind::ConditionalOp: {
            auto& conditional = expr.as<ConditionalExpression>();
            return 1 + expressionComplexity(conditional.left()) +
                   expressionComplexity(conditional.right());
        }
        default:
            return 0;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (expressionComplexity(expr.right()) >= 4)
            diags.add(diag::ComplexExpression, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace complex_expression

using namespace complex_expression;

class ComplexExpression : public TidyCheck {
public:
    [[maybe_unused]] explicit ComplexExpression(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ComplexExpression; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Complex Expression should be avoided";
    }
    std::string name() const override { return "ComplexExpression"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Complex Expression should be avoided";
    }
};

REGISTER(ComplexExpression, ComplexExpression, TidyKind::Synthesis)
