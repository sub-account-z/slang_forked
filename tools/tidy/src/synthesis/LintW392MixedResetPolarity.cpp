// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/ValueSymbol.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w392_mixed_reset_polarity {

static std::string normalizeName(std::string_view name) {
    std::string result(name);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

static bool isResetLikeName(std::string_view name) {
    auto lowered = normalizeName(name);
    return lowered.find("rst") != std::string::npos || lowered.find("reset") != std::string::npos ||
           lowered.find("clear") != std::string::npos || lowered.find("preset") != std::string::npos ||
           lowered.find("srst") != std::string::npos;
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

static const ValueSymbol* getConditionSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* unary = unwrapped.as_if<UnaryExpression>())
        return getBaseValueSymbol(unary->operand());
    return getBaseValueSymbol(unwrapped);
}

static std::optional<bool> conditionPolarity(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* named = unwrapped.as_if<NamedValueExpression>()) {
        if (isResetLikeName(named->symbol.name))
            return true;
    }

    if (auto* unary = unwrapped.as_if<UnaryExpression>()) {
        auto& operand = unary->operand().unwrapImplicitConversions();
        if ((unary->op == UnaryOperator::LogicalNot || unary->op == UnaryOperator::BitwiseNot) &&
            operand.kind == ExpressionKind::NamedValue) {
            auto& named = operand.as<NamedValueExpression>();
            if (isResetLikeName(named.symbol.name))
                return false;
        }
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::vector<std::unordered_map<const ValueSymbol*, unsigned>> polarityMaskStack;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    bool notePolarity(const ValueSymbol* symbol, bool activeHigh, SourceLocation location) {
        if (polarityMaskStack.empty())
            return false;

        if (!symbol || !isResetLikeName(symbol->name))
            return false;

        auto& stored = polarityMaskStack.back()[symbol];
        stored |= activeHigh ? 1u : 2u;
        if (stored == 3u) {
            diags.add(diag::LintW392MixedResetPolarity, location);
            return true;
        }
        return false;
    }

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* timed = symbol.getBody().as_if<TimedStatement>();
        auto* conditional = timed ? getTopConditional(timed->stmt) : getTopConditional(symbol.getBody());
        while (conditional) {
            for (auto& condition : conditional->conditions) {
                if (!condition.expr)
                    continue;

                auto polarity = conditionPolarity(*condition.expr);
                if (!polarity)
                    continue;

                if (notePolarity(getConditionSymbol(*condition.expr), *polarity,
                                 condition.expr->sourceRange.start()))
                    return;
            }

            conditional = conditional->ifFalse ? conditional->ifFalse->as_if<ConditionalStatement>() : nullptr;
        }

        if (!timed)
            return;

        auto visitEvent = [&](const SignalEventControl& control) {
            if (control.edge != EdgeKind::PosEdge && control.edge != EdgeKind::NegEdge)
                return false;

            return notePolarity(getBaseValueSymbol(control.expr), control.edge == EdgeKind::PosEdge,
                                control.expr.sourceRange.start());
        };

        if (timed->timing.kind == TimingControlKind::SignalEvent) {
            visitEvent(timed->timing.as<SignalEventControl>());
        }
        else if (timed->timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed->timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent &&
                    visitEvent(event->as<SignalEventControl>())) {
                    return;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        polarityMaskStack.emplace_back();
        visitDefault(symbol);
        polarityMaskStack.pop_back();
    }
};

} // namespace lint_w392_mixed_reset_polarity

using namespace lint_w392_mixed_reset_polarity;

class LintW392MixedResetPolarity : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW392MixedResetPolarity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW392MixedResetPolarity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use a reset or set with both positive and negative polarity within the same design unit";
    }
    std::string name() const override { return "LintW392MixedResetPolarity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use a reset or set with both positive and negative polarity within the same design unit";
    }
};

REGISTER(LintW392MixedResetPolarity, LintW392MixedResetPolarity, TidyKind::Synthesis)
