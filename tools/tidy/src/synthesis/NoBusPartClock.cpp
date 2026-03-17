// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"

using namespace slang;
using namespace slang::ast;

namespace no_bus_part_clock {

static bool usesBusPartAsClock(const TimingControl& timing) {
    auto isBusPart = [](const Expression& expr) {
        return ElementSelectExpression::isKind(expr.kind) ||
               RangeSelectExpression::isKind(expr.kind);
    };

    auto hasBusPartClock = [&](const SignalEventControl& control) {
        return control.edge != EdgeKind::None && isBusPart(control.expr);
    };

    if (timing.kind == TimingControlKind::SignalEvent)
        return hasBusPartClock(timing.as<SignalEventControl>());

    if (timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent &&
                hasBusPartClock(ev->as<SignalEventControl>())) {
                return true;
            }
        }
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (usesBusPartAsClock(timed.timing))
            diags.add(diag::NoBusPartClock, symbol.location);
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_bus_part_clock

using namespace no_bus_part_clock;

class NoBusPartClock : public TidyCheck {
public:
    [[maybe_unused]] explicit NoBusPartClock(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoBusPartClock; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Bus bits or slices should not be used as clocks";
    }
    std::string name() const override { return "NoBusPartClock"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Bus bits or slices should not be used as clocks";
    }
};

REGISTER(NoBusPartClock, NoBusPartClock, TidyKind::Synthesis)
