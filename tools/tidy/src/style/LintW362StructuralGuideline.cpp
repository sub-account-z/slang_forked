// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w362_structural_guideline {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

static bool isConstantZero(const Expression& expr) {
    if (auto* constant = expr.getConstant()) {
        if (constant->isInteger()) {
            auto value = constant->integer();
            return !value.hasUnknown() && value.countOnes() == 0;
        }
    }

    auto& unwrapped = unwrapConversions(expr);
    if (!IntegerLiteral::isKind(unwrapped.kind))
        return false;

    auto value = unwrapped.as<IntegerLiteral>().getValue();
    return !value.hasUnknown() && value.countOnes() == 0;
}

static bitwidth_t comparisonWidth(const Expression& expr);

static bitwidth_t comparisonWidth(const Expression& expr) {
    auto& unwrapped = unwrapConversions(expr);
    auto typeWidth = unwrapped.type->getBitWidth();

    switch (unwrapped.kind) {
        case ExpressionKind::IntegerLiteral:
        case ExpressionKind::UnbasedUnsizedIntegerLiteral:
            return typeWidth;
        case ExpressionKind::UnaryOp: {
            auto& unary = unwrapped.as<UnaryExpression>();
            if (unary.op == UnaryOperator::LogicalNot)
                return 1;
            return comparisonWidth(unary.operand());
        }
        case ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<BinaryExpression>();
            auto leftWidth = comparisonWidth(binary.left());
            auto rightWidth = comparisonWidth(binary.right());

            switch (binary.op) {
                case BinaryOperator::Add:
                case BinaryOperator::Subtract:
                    return std::max(leftWidth, rightWidth) + 1;
                default: {
                    auto effectiveWidth = unwrapped.getEffectiveWidth().value_or(typeWidth);
                    return std::max({typeWidth, effectiveWidth, leftWidth, rightWidth});
                }
            }
        }
        default: {
            auto effectiveWidth = unwrapped.getEffectiveWidth().value_or(typeWidth);
            return std::max(typeWidth, effectiveWidth);
        }
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (!OpInfo::isComparison(expr.op))
            return;

        if (isConstantZero(expr.left()) || isConstantZero(expr.right()))
            return;

        auto leftWidth = comparisonWidth(expr.left());
        auto rightWidth = comparisonWidth(expr.right());

        if (leftWidth != rightWidth)
            diags.add(diag::LintW362StructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w362_structural_guideline

using namespace lint_w362_structural_guideline;

class LintW362StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW362StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW362StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports an arithmetic comparison operator with unequal length";
    }
    std::string name() const override { return "LintW362StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports an arithmetic comparison operator with unequal length";
    }
};

REGISTER(LintW362StructuralGuideline, LintW362StructuralGuideline, TidyKind::Style)
