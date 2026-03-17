// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace badimplicit_sm1 {

static size_t countEdgeSensitiveEvents(const TimedStatement& timed) {
    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return timed.timing.as<SignalEventControl>().edge != EdgeKind::None ? 1u : 0u;

    if (timed.timing.kind == TimingControlKind::EventList) {
        size_t count = 0;
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                count++;
            }
        }
        return count;
    }

    return 0;
}

static bool isImplicitSequentialAlways(const ProceduralBlockSymbol& symbol) {
    if (symbol.procedureKind != ProceduralBlockKind::Always)
        return false;

    auto& body = symbol.getBody();
    if (body.kind != StatementKind::Timed)
        return false;

    return countEdgeSensitiveEvents(body.as<TimedStatement>()) >= 2;
}

static void reportImplicitSequentialAlways(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::BadimplicitSM1, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isImplicitSequentialAlways(symbol))
            reportImplicitSequentialAlways(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace badimplicit_sm1

using namespace badimplicit_sm1;

class BadimplicitSM1 : public TidyCheck {
public:
    [[maybe_unused]] explicit BadimplicitSM1(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::BadimplicitSM1; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the sequential logic in a non-synthesizable modelling style where clock and reset cann...";
    }
    std::string name() const override { return "BadimplicitSM1"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the sequential logic in a non-synthesizable modelling style where clock and reset cann...";
    }
};

REGISTER(BadimplicitSM1, BadimplicitSM1, TidyKind::Synthesis)
