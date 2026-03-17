// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/ValueSymbol.h"

#include <set>

using namespace slang;
using namespace slang::ast;

namespace readclock {

static void reportClockRead(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::Readclock, location);
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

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

static bool hasEdgeSensitiveEvent(const TimedStatement& timed) {
    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return timed.timing.as<SignalEventControl>().edge != EdgeKind::None;

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent &&
                ev->as<SignalEventControl>().edge != EdgeKind::None) {
                return true;
            }
        }
    }

    return false;
}

static void collectClockSignals(const TimedStatement& timed,
                                std::set<const ValueSymbol*>& clockSignals) {
    auto addClockSignal = [&](const SignalEventControl& control) {
        if (auto* symbol = getBaseValueSymbol(control.expr))
            clockSignals.emplace(symbol);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        auto& control = timed.timing.as<SignalEventControl>();
        if (control.edge != EdgeKind::None)
            addClockSignal(control);
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        bool foundClock = false;
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind != TimingControlKind::SignalEvent)
                continue;

            auto& control = ev->as<SignalEventControl>();
            if (control.edge != EdgeKind::None) {
                addClockSignal(control);
                foundClock = true;
            }

            if (foundClock)
                break;
        }
    }
}

struct ClockReadVisitor : ASTVisitor<ClockReadVisitor, true, true, false, true> {
    const std::set<const ValueSymbol*>& clockSignals;
    bool readClock = false;

    explicit ClockReadVisitor(const std::set<const ValueSymbol*>& clockSignals) :
        clockSignals(clockSignals) {}

    void handle(const NamedValueExpression& expr) {
        if (clockSignals.count(&expr.symbol))
            readClock = true;
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (!hasEdgeSensitiveEvent(timed))
            return;

        std::set<const ValueSymbol*> clockSignals;
        collectClockSignals(timed, clockSignals);
        if (clockSignals.empty())
            return;

        ClockReadVisitor visitor(clockSignals);
        timed.stmt.visit(visitor);
        if (visitor.readClock)
            reportClockRead(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace readclock

using namespace readclock;

class Readclock : public TidyCheck {
public:
    [[maybe_unused]] explicit Readclock(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::Readclock; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Unsynthesizable implicit sequential logic: clock read inside always block";
    }
    std::string name() const override { return "Readclock"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Unsynthesizable implicit sequential logic: clock read inside always block";
    }
};

REGISTER(Readclock, Readclock, TidyKind::Synthesis)
