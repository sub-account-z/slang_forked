// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/parsing/TokenKind.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <optional>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;
using slang::parsing::TokenKind;

namespace active_low_signal_name {

static void reportActiveLowViolation(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ActiveLowSignalName, location);
}

static bool hasActiveLowSuffix(std::string_view name) {
    return name.ends_with("_n") || name.ends_with("_ni") || name.ends_with("_b");
}

static std::optional<std::string_view> getActiveLowConditionName(const Expression& expr) {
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

static std::optional<std::string_view> getIdentifierName(const syntax::ExpressionSyntax& expr) {
    if (expr.kind == SyntaxKind::IdentifierName)
        return expr.as<IdentifierNameSyntax>().identifier.valueText();

    return std::nullopt;
}

static bool isZeroLiteral(const syntax::ExpressionSyntax& expr) {
    switch (expr.kind) {
        case SyntaxKind::IntegerLiteralExpression:
            return expr.as<LiteralExpressionSyntax>().literal.rawText() == "0";
        case SyntaxKind::IntegerVectorExpression: {
            auto valueText = expr.as<IntegerVectorExpressionSyntax>().value.rawText();
            return valueText == "0";
        }
        default:
            return false;
    }
}

static std::optional<std::string_view> getActiveLowConditionName(const syntax::ExpressionSyntax& expr) {
    switch (expr.kind) {
        case SyntaxKind::UnaryLogicalNotExpression: {
            auto& unary = expr.as<PrefixUnaryExpressionSyntax>();
            if (unary.operatorToken.kind == TokenKind::Exclamation)
                return getIdentifierName(*unary.operand);
            return std::nullopt;
        }
        case SyntaxKind::EqualityExpression: {
            auto& binary = expr.as<BinaryExpressionSyntax>();
            if (binary.operatorToken.kind != TokenKind::DoubleEquals)
                return std::nullopt;

            if (auto name = getIdentifierName(*binary.left); name && isZeroLiteral(*binary.right))
                return name;
            if (auto name = getIdentifierName(*binary.right); name && isZeroLiteral(*binary.left))
                return name;
            return std::nullopt;
        }
        default:
            return std::nullopt;
    }
}

struct AlwaysSyntaxVisitor : public SyntaxVisitor<AlwaysSyntaxVisitor> {
    Diagnostics& diags;
    bool reported = false;

    explicit AlwaysSyntaxVisitor(Diagnostics& diagnostics) : diags(diagnostics) {}

    void handle(const TimingControlStatementSyntax& syntax) {
        inspectTimingControl(*syntax.timingControl);
        if (!reported)
            visitDefault(syntax);
    }

    void handle(const ConditionalStatementSyntax& syntax) {
        if (reported)
            return;

        for (auto* condition : syntax.predicate->conditions) {
            auto name = getActiveLowConditionName(*condition->expr);
            if (name && !hasActiveLowSuffix(*name)) {
                reportActiveLowViolation(diags, condition->expr->sourceRange().start());
                reported = true;
                return;
            }
        }

        visitDefault(syntax);
    }

    void handle(const SignalEventExpressionSyntax& syntax) {
        if (reported)
            return;

        if (syntax.edge.kind == TokenKind::NegEdgeKeyword) {
            if (auto name = getIdentifierName(*syntax.expr); name && !hasActiveLowSuffix(*name)) {
                reportActiveLowViolation(diags, syntax.expr->sourceRange().start());
                reported = true;
                return;
            }
        }

        visitDefault(syntax);
    }

private:
    void inspectTimingControl(const TimingControlSyntax& syntax) {
        if (reported)
            return;

        switch (syntax.kind) {
            case SyntaxKind::EventControl:
                inspectEventExpression(*syntax.as<EventControlSyntax>().eventName);
                break;
            case SyntaxKind::RepeatedEventControl: {
                auto* eventControl = syntax.as<RepeatedEventControlSyntax>().eventControl;
                if (eventControl)
                    inspectTimingControl(*eventControl);
                break;
            }
            default:
                break;
        }
    }

    void inspectEventExpression(const SyntaxNode& expr) {
        if (reported)
            return;

        switch (expr.kind) {
            case SyntaxKind::SignalEventExpression: {
                auto& event = expr.as<SignalEventExpressionSyntax>();
                if (event.edge.kind == TokenKind::NegEdgeKeyword) {
                    if (auto name = getIdentifierName(*event.expr); name && !hasActiveLowSuffix(*name)) {
                        reportActiveLowViolation(diags, event.expr->sourceRange().start());
                        reported = true;
                    }
                }
                break;
            }
            case SyntaxKind::BinaryEventExpression: {
                auto& binary = expr.as<BinaryEventExpressionSyntax>();
                inspectEventExpression(*binary.left);
                inspectEventExpression(*binary.right);
                break;
            }
            case SyntaxKind::ParenthesizedEventExpression:
                inspectEventExpression(*expr.as<ParenthesizedEventExpressionSyntax>().expr);
                break;
            default:
                break;
        }
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind == ProceduralBlockKind::Always) {
            if (auto* syntax = symbol.getSyntax()) {
                AlwaysSyntaxVisitor syntaxVisitor(diags);
                syntax->visit(syntaxVisitor);
                if (syntaxVisitor.reported)
                    return;
            }
        }

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            auto& event = timed.timing.as<SignalEventControl>();
            if (event.edge == EdgeKind::NegEdge) {
                if (auto* ref = event.expr.getSymbolReference(); ref && !hasActiveLowSuffix(ref->name)) {
                    reportActiveLowViolation(diags, event.expr.sourceRange.start());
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

                if (auto* ref = event.expr.getSymbolReference(); ref && !hasActiveLowSuffix(ref->name)) {
                    reportActiveLowViolation(diags, event.expr.sourceRange.start());
                    return;
                }
            }
        }
    }

    void handle(const ConditionalStatement& statement) {
        for (auto& condition : statement.conditions) {
            auto name = getActiveLowConditionName(*condition.expr);
            if (name && !hasActiveLowSuffix(*name)) {
                reportActiveLowViolation(diags, condition.expr->sourceRange.start());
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

} // namespace active_low_signal_name

using namespace active_low_signal_name;

class ActiveLowSignalName : public TidyCheck {
public:
    [[maybe_unused]] explicit ActiveLowSignalName(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ActiveLowSignalName; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Active-low signal name does not follow the naming convention";
    }
    std::string name() const override { return "ActiveLowSignalName"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Active-low signal name does not follow the naming convention";
    }
};

REGISTER(ActiveLowSignalName, ActiveLowSignalName, TidyKind::Style)
