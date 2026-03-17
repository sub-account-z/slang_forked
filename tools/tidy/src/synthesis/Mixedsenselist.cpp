// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace mixedsenselist {

static bool hasMixedSensitivityKinds(const TimedStatement& timed) {
    std::vector<const SignalEventControl*> events;
    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        events.push_back(&timed.timing.as<SignalEventControl>());
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent)
                events.push_back(&ev->as<SignalEventControl>());
        }
    }

    bool hasEdge = false;
    bool hasLevel = false;
    for (auto* event : events) {
        if (event->edge == EdgeKind::None)
            hasLevel = true;
        else
            hasEdge = true;
    }

    return hasEdge && hasLevel;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (hasMixedSensitivityKinds(timed))
            diags.add(diag::Mixedsenselist, symbol.location);
    }
};

} // namespace mixedsenselist

using namespace mixedsenselist;

class Mixedsenselist : public TidyCheck {
public:
    [[maybe_unused]] explicit Mixedsenselist(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::Mixedsenselist; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Mixed conditions in sensitivity list may not be synthesizable (Verilog) Edge and level conditions..."; }
    std::string name() const override { return "Mixedsenselist"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Mixed conditions in sensitivity list may not be synthesizable (Verilog) Edge and level conditions..."; }
};

REGISTER(Mixedsenselist, Mixedsenselist, TidyKind::Synthesis)
