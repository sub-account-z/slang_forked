// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/Compilation.h"
#include "slang/diagnostics/ExpressionsDiags.h"
#include "slang/diagnostics/Diagnostics.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"

#include <algorithm>

using namespace slang;
using namespace slang::ast;

namespace {

static bitwidth_t fallbackWidth(const ast::Expression& expr) {
    return expr.type->getBitWidth();
}

static std::optional<uint64_t> constantUInt(const ast::Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (unwrapped.kind == ast::ExpressionKind::IntegerLiteral) {
        auto value = unwrapped.as<ast::IntegerLiteral>().getValue();
        if (!value.hasUnknown())
            return value.as<uint64_t>();
    }
    return std::nullopt;
}

static bitwidth_t maxShiftAmount(const ast::Expression& expr);

static bitwidth_t effectiveWidth(const ast::Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (unwrapped.kind == ast::ExpressionKind::Conversion) {
        auto& conversion = unwrapped.as<ast::ConversionExpression>();
        return conversion.isImplicit() ? effectiveWidth(conversion.operand()) : fallbackWidth(unwrapped);
    }

    return std::max<bitwidth_t>(1, unwrapped.getEffectiveWidth().value_or(fallbackWidth(unwrapped)));
}

static bitwidth_t strictWidth(const ast::Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    switch (unwrapped.kind) {
        case ast::ExpressionKind::IntegerLiteral:
        case ast::ExpressionKind::UnbasedUnsizedIntegerLiteral:
            return fallbackWidth(unwrapped);
        case ast::ExpressionKind::UnaryOp: {
            auto& unary = unwrapped.as<ast::UnaryExpression>();
            if (unary.op == ast::UnaryOperator::LogicalNot)
                return 1;
            return strictWidth(unary.operand());
        }
        case ast::ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<ast::BinaryExpression>();
            auto leftWidth = strictWidth(binary.left());
            auto rightWidth = strictWidth(binary.right());

            switch (binary.op) {
                case ast::BinaryOperator::Add:
                case ast::BinaryOperator::Subtract:
                    return std::max(leftWidth, rightWidth) + 1;
                case ast::BinaryOperator::LogicalShiftLeft:
                case ast::BinaryOperator::ArithmeticShiftLeft:
                    return leftWidth + maxShiftAmount(binary.right());
                case ast::BinaryOperator::LogicalShiftRight:
                case ast::BinaryOperator::ArithmeticShiftRight:
                    if (auto amount = constantUInt(binary.right()))
                        return bitwidth_t(std::max<uint64_t>(1, leftWidth > *amount ?
                                                                  uint64_t(leftWidth) - *amount :
                                                                  1));
                    return leftWidth;
                default:
                    return unwrapped.getEffectiveWidth().value_or(fallbackWidth(unwrapped));
            }
        }
        case ast::ExpressionKind::ConditionalOp: {
            auto& conditional = unwrapped.as<ast::ConditionalExpression>();
            return std::max(strictWidth(conditional.left()), strictWidth(conditional.right()));
        }
        case ast::ExpressionKind::Conversion: {
            auto& conversion = unwrapped.as<ast::ConversionExpression>();
            if (conversion.isImplicit())
                return strictWidth(conversion.operand());
            return fallbackWidth(unwrapped);
        }
        case ast::ExpressionKind::Concatenation: {
            bitwidth_t total = 0;
            for (auto operand : unwrapped.as<ast::ConcatenationExpression>().operands())
                total += strictWidth(*operand);
            return total;
        }
        case ast::ExpressionKind::Replication: {
            auto& replication = unwrapped.as<ast::ReplicationExpression>();
            auto count = constantUInt(replication.count()).value_or(1);
            return bitwidth_t(count * strictWidth(replication.concat()));
        }
        case ast::ExpressionKind::Streaming:
            return bitwidth_t(unwrapped.as<ast::StreamingConcatenationExpression>().getBitstreamWidth());
        default:
            return unwrapped.getEffectiveWidth().value_or(fallbackWidth(unwrapped));
    }
}

static bitwidth_t maxShiftAmount(const ast::Expression& expr) {
    if (auto value = constantUInt(expr))
        return bitwidth_t(*value);

    auto width = strictWidth(expr);
    if (width >= 30)
        return (1u << 30) - 1;

    return bitwidth_t((1u << width) - 1);
}

static bool isSimpleScalarAssignment(const ast::AssignmentExpression& expr) {
    if (expr.left().type->getBitWidth() != 1)
        return false;

    auto& rhs = expr.right().unwrapImplicitConversions();
    switch (rhs.kind) {
        case ast::ExpressionKind::IntegerLiteral:
        case ast::ExpressionKind::UnbasedUnsizedIntegerLiteral:
        case ast::ExpressionKind::NamedValue:
        case ast::ExpressionKind::ElementSelect:
        case ast::ExpressionKind::RangeSelect:
        case ast::ExpressionKind::MemberAccess:
            return strictWidth(rhs) == 1;
        default:
            return false;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ast::AssignmentExpression& expr) {
        if (isSimpleScalarAssignment(expr))
            return;

        auto lhsWidth = expr.left().type->getBitWidth();
        auto rhsWidth = std::max(strictWidth(expr.right()), effectiveWidth(expr.right()));
        if (lhsWidth > rhsWidth)
            diags.add(diag::LintW164bStructuralGuideline, expr.sourceRange.start());
    }

    void handle(const ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace

class LintW164bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW164bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& diag : root.getCompilation().getAllDiagnostics()) {
            if (diag.isError()) {
                diagnostics.add(diag::LintW164bStructuralGuideline, diag.location);
                return false;
            }
        }

        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW164bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies assignments in which the LHS width is greater than the RHS width";
    }
    std::string name() const override { return "LintW164bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies assignments in which the LHS width is greater than the RHS width";
    }
};

REGISTER(LintW164bStructuralGuideline, LintW164bStructuralGuideline, TidyKind::Style)
