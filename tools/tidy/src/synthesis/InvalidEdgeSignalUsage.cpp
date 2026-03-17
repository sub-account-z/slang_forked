// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_set>

#include "slang/ast/TimingControl.h"

using namespace slang;
using namespace slang::ast;

namespace invalid_edge_signal_usage {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    const Expression& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isEdgeSensitiveBlock(const ProceduralBlockSymbol& symbol) {
    auto& body = symbol.getBody();
    if (body.kind != StatementKind::Timed)
        return false;

    auto& timed = body.as<TimedStatement>();
    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return timed.timing.as<SignalEventControl>().edge != EdgeKind::None;

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                return true;
            }
        }
    }

    return false;
}

static std::unordered_set<const ValueSymbol*> collectTriggerSignals(const ProceduralBlockSymbol& symbol) {
    std::unordered_set<const ValueSymbol*> result;
    auto& timed = symbol.getBody().as<TimedStatement>();

    auto addEvent = [&](const SignalEventControl& event) {
        if (event.edge == EdgeKind::None)
            return;

        if (auto* signal = getBaseValueSymbol(event.expr))
            result.emplace(signal);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        addEvent(timed.timing.as<SignalEventControl>());
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent)
                addEvent(event->as<SignalEventControl>());
        }
    }

    return result;
}

struct TriggerUsageVisitor : ASTVisitor<TriggerUsageVisitor, true, true, false, true> {
    explicit TriggerUsageVisitor(const std::unordered_set<const ValueSymbol*>& triggerSignals) :
        triggerSignals(triggerSignals) {}

    void handle(const NamedValueExpression& expr) {
        if (!allowConditionUse && triggerSignals.contains(&expr.symbol) && !location)
            location = expr.sourceRange.start();
    }

    void handle(const ElementSelectExpression& expr) {
        if (!allowConditionUse) {
            if (auto* signal = getBaseValueSymbol(expr); signal && triggerSignals.contains(signal) &&
                !location) {
                location = expr.sourceRange.start();
                return;
            }
        }

        visitDefault(expr);
    }

    void handle(const RangeSelectExpression& expr) {
        if (!allowConditionUse) {
            if (auto* signal = getBaseValueSymbol(expr); signal && triggerSignals.contains(signal) &&
                !location) {
                location = expr.sourceRange.start();
                return;
            }
        }

        visitDefault(expr);
    }

    void handle(const MemberAccessExpression& expr) {
        if (!allowConditionUse) {
            if (auto* signal = getBaseValueSymbol(expr); signal && triggerSignals.contains(signal) &&
                !location) {
                location = expr.sourceRange.start();
                return;
            }
        }

        visitDefault(expr);
    }

    void handle(const ConditionalStatement& stmt) {
        bool previous = allowConditionUse;
        allowConditionUse = true;
        for (auto& condition : stmt.conditions) {
            condition.expr->visit(*this);
            if (location)
                break;
        }

        allowConditionUse = previous;
        if (location)
            return;

        stmt.ifTrue.visit(*this);
        if (!location && stmt.ifFalse)
            stmt.ifFalse->visit(*this);
    }

    const std::unordered_set<const ValueSymbol*>& triggerSignals;
    bool allowConditionUse = false;
    std::optional<SourceLocation> location;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!isEdgeSensitiveBlock(symbol))
            return;

        auto triggerSignals = collectTriggerSignals(symbol);
        if (triggerSignals.empty())
            return;

        auto& timed = symbol.getBody().as<TimedStatement>();
        TriggerUsageVisitor visitor(triggerSignals);
        timed.stmt.visit(visitor);
        if (visitor.location)
            diags.add(diag::InvalidEdgeSignalUsage, *visitor.location);
    }
};

} // namespace invalid_edge_signal_usage

using namespace invalid_edge_signal_usage;

class InvalidEdgeSignalUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit InvalidEdgeSignalUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::InvalidEdgeSignalUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Avoid using block trigger signals except as a clock, reset or set in a sequential block"; }
    std::string name() const override { return "InvalidEdgeSignalUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Avoid using block trigger signals except as a clock, reset or set in a sequential block"; }
};

REGISTER(InvalidEdgeSignalUsage, InvalidEdgeSignalUsage, TidyKind::Synthesis)
