// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>

using namespace slang;
using namespace slang::ast;

namespace self_determined_expression {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

static std::optional<uint64_t> constantUInt(const Expression& expr) {
    auto& unwrapped = unwrapConversions(expr);
    if (unwrapped.kind == ExpressionKind::IntegerLiteral) {
        auto value = unwrapped.as<IntegerLiteral>().getValue();
        if (!value.hasUnknown())
            return value.as<uint64_t>();
    }
    return std::nullopt;
}

static bitwidth_t strictWidth(const Expression& expr) {
    auto& unwrapped = unwrapConversions(expr);
    if (unwrapped.kind != ExpressionKind::BinaryOp)
        return unwrapped.getEffectiveWidth().value_or(unwrapped.type->getBitWidth());

    auto& binary = unwrapped.as<BinaryExpression>();
    switch (binary.op) {
        case BinaryOperator::Add:
        case BinaryOperator::Subtract:
            return std::max(strictWidth(binary.left()), strictWidth(binary.right())) + 1;
        case BinaryOperator::Multiply:
            return std::max(strictWidth(binary.left()), strictWidth(binary.right()));
        case BinaryOperator::LogicalShiftLeft:
        case BinaryOperator::ArithmeticShiftLeft: {
            auto shift = constantUInt(binary.right()).value_or(strictWidth(binary.right()));
            return strictWidth(binary.left()) + bitwidth_t(shift);
        }
        default:
            return unwrapped.getEffectiveWidth().value_or(unwrapped.type->getBitWidth());
    }
}

static bool hasSelfDeterminedWidthRisk(const Expression& expr, bitwidth_t lhsWidth) {
    auto& unwrapped = unwrapConversions(expr);
    if (unwrapped.kind != ExpressionKind::BinaryOp)
        return false;

    auto& binary = unwrapped.as<BinaryExpression>();
    if (OpInfo::isShift(binary.op)) {
        auto& shiftBase = unwrapConversions(binary.left());
        if (shiftBase.kind == ExpressionKind::BinaryOp) {
            auto& inner = shiftBase.as<BinaryExpression>();
            if ((inner.op == BinaryOperator::Multiply || inner.op == BinaryOperator::Add ||
                 inner.op == BinaryOperator::Subtract) &&
                strictWidth(unwrapped) > lhsWidth) {
                return true;
            }
        }
    }

    return hasSelfDeterminedWidthRisk(binary.left(), lhsWidth) ||
           hasSelfDeterminedWidthRisk(binary.right(), lhsWidth);
}

static void reportSelfDeterminedExpression(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::SelfDeterminedExpression, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::AssignmentExpression& expr) {
        auto lhsWidth = expr.left().type->getBitWidth();
        if (hasSelfDeterminedWidthRisk(expr.right(), lhsWidth))
            reportSelfDeterminedExpression(diags, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace self_determined_expression

using namespace self_determined_expression;

class SelfDeterminedExpression : public TidyCheck {
public:
    [[maybe_unused]] explicit SelfDeterminedExpression(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SelfDeterminedExpression; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Self determined expression present in the design";
    }
    std::string name() const override { return "SelfDeterminedExpression"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Self determined expression present in the design";
    }
};

REGISTER(SelfDeterminedExpression, SelfDeterminedExpression, TidyKind::Synthesis)
