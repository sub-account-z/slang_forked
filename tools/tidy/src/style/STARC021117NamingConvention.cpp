// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <optional>

using namespace slang;
using namespace slang::ast;

namespace starc021117_naming_convention {

static bool hasNegativeLogicSuffix(std::string_view name) {
    return name.ends_with("_n") || name.ends_with("_ni") || name.ends_with("_b");
}

static std::optional<std::string_view> getNegativeLogicConditionName(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (unwrapped.kind == ExpressionKind::UnaryOp) {
        auto& unary = unwrapped.as<UnaryExpression>();
        if (unary.op == UnaryOperator::LogicalNot &&
            unary.operand().kind == ExpressionKind::NamedValue) {
            return unary.operand().as<NamedValueExpression>().symbol.name;
        }
    }

    if (unwrapped.kind == ExpressionKind::BinaryOp) {
        auto& binary = unwrapped.as<BinaryExpression>();
        if (binary.op != BinaryOperator::Equality)
            return std::nullopt;

        auto getZeroComparedName = [](const Expression& left, const Expression& right)
            -> std::optional<std::string_view> {
            if (left.kind != ExpressionKind::NamedValue)
                return std::nullopt;

            auto& rhs = right.unwrapImplicitConversions();
            if (!IntegerLiteral::isKind(rhs.kind))
                return std::nullopt;

            auto value = rhs.as<IntegerLiteral>().getValue().as<int32_t>();
            if (value && *value == 0)
                return left.as<NamedValueExpression>().symbol.name;

            return std::nullopt;
        };

        if (auto name = getZeroComparedName(binary.left(), binary.right()))
            return name;
        if (auto name = getZeroComparedName(binary.right(), binary.left()))
            return name;
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            auto& event = timed.timing.as<SignalEventControl>();
            if (event.edge == EdgeKind::NegEdge) {
                if (auto* ref = event.expr.getSymbolReference(); ref && !hasNegativeLogicSuffix(ref->name)) {
                    diags.add(diag::STARC021117NamingConvention, event.expr.sourceRange.start());
                    return;
                }
            }
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* item : timed.timing.as<EventListControl>().events) {
                if (item->kind != TimingControlKind::SignalEvent)
                    continue;

                auto& event = item->as<SignalEventControl>();
                if (event.edge != EdgeKind::NegEdge)
                    continue;

                if (auto* ref = event.expr.getSymbolReference(); ref && !hasNegativeLogicSuffix(ref->name)) {
                    diags.add(diag::STARC021117NamingConvention, event.expr.sourceRange.start());
                    return;
                }
            }
        }
    }

    void handle(const ConditionalStatement& statement) {
        for (auto& condition : statement.conditions) {
            auto name = getNegativeLogicConditionName(*condition.expr);
            if (name && !hasNegativeLogicSuffix(*name)) {
                diags.add(diag::STARC021117NamingConvention, condition.expr->sourceRange.start());
                return;
            }
        }

        visitDefault(statement);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021117_naming_convention

using namespace starc021117_naming_convention;

class STARC021117NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021117NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021117NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Negative logic signals must follow the recommended naming convention";
    }
    std::string name() const override { return "STARC021117NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Negative logic signals must follow the recommended naming convention";
    }
};

REGISTER(STARC021117NamingConvention, STARC021117NamingConvention, TidyKind::Style)
