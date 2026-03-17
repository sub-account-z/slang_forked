// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace redundant_logical_op {

static std::optional<bool> getBoolConstant(const Expression& expr) {
    if (expr.kind == ExpressionKind::IntegerLiteral) {
        auto value = expr.as<IntegerLiteral>().getValue().as<int32_t>();
        if (value && (*value == 0 || *value == 1))
            return *value == 1;
    }

    if (expr.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral) {
        auto value = expr.as<UnbasedUnsizedIntegerLiteral>().getLiteralValue();
        if (!value.isUnknown())
            return bool(value);
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (expr.op != BinaryOperator::LogicalAnd && expr.op != BinaryOperator::LogicalOr)
            return;

        if (expr.left().isEquivalentTo(expr.right())) {
            diags.add(diag::RedundantLogicalOp, expr.sourceRange.start());
            return;
        }

        auto leftConst = getBoolConstant(expr.left());
        auto rightConst = getBoolConstant(expr.right());

        if (expr.op == BinaryOperator::LogicalOr) {
            if (leftConst.has_value() || rightConst.has_value())
                diags.add(diag::RedundantLogicalOp, expr.sourceRange.start());
        }
        else {
            if (leftConst.has_value() || rightConst.has_value())
                diags.add(diag::RedundantLogicalOp, expr.sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace redundant_logical_op

using namespace redundant_logical_op;

class RedundantLogicalOp : public TidyCheck {
public:
    [[maybe_unused]] explicit RedundantLogicalOp(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::RedundantLogicalOp; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Logical operation result is same as one of the operands or is a constant";
    }
    std::string name() const override { return "RedundantLogicalOp"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Logical operation result is same as one of the operands or is a constant";
    }
};

REGISTER(RedundantLogicalOp, RedundantLogicalOp, TidyKind::Synthesis)
