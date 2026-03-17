// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace clock_phase {

struct ClockEdgeUsage {
    bool posedge = false;
    bool negedge = false;
    SourceLocation location;
};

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

static void reportMixedClockPhases(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ClockPhase, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_map<const ValueSymbol*, ClockEdgeUsage> clockUsage;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF) {
            return;
        }

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        auto addEvent = [&](const SignalEventControl& control) {
            auto* signal = getBaseValueSymbol(control.expr);
            if (!signal)
                return;

            auto& usage = clockUsage[signal];
            if (!usage.location)
                usage.location = symbol.location;

            if (control.edge == EdgeKind::PosEdge)
                usage.posedge = true;
            else if (control.edge == EdgeKind::NegEdge)
                usage.negedge = true;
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
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void finalize() {
        for (auto& [signal, usage] : clockUsage) {
            if (usage.posedge && usage.negedge) {
                reportMixedClockPhases(diags, usage.location);
                return;
            }
        }
    }
};

} // namespace clock_phase

using namespace clock_phase;

class ClockPhase : public TidyCheck {
public:
    [[maybe_unused]] explicit ClockPhase(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ClockPhase; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Both positive and negative edges of a clock are used in this design";
    }
    std::string name() const override { return "ClockPhase"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Both positive and negative edges of a clock are used in this design";
    }
};

REGISTER(ClockPhase, ClockPhase, TidyKind::Synthesis)
