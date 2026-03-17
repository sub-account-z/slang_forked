// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace starc021431b_structural_guideline {

static void collectEdgeUses(const TimingControl& timing,
                            std::unordered_map<std::string_view, EdgeKind>& seenEdges,
                            Diagnostics& diags, SourceLocation location) {
    auto handleSignal = [&](const SignalEventControl& control) {
        if (control.edge == EdgeKind::None)
            return;

        auto* symbol = control.expr.getSymbolReference();
        if (!symbol)
            return;

        auto [it, inserted] = seenEdges.emplace(symbol->name, control.edge);
        if (!inserted && it->second != control.edge)
            diags.add(diag::STARC021431bStructuralGuideline, location);
    };

    if (timing.kind == TimingControlKind::SignalEvent) {
        handleSignal(timing.as<SignalEventControl>());
    }
    else if (timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent)
                handleSignal(ev->as<SignalEventControl>());
        }
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_map<std::string_view, EdgeKind> seenEdges;

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if ((symbol.procedureKind != ProceduralBlockKind::AlwaysFF &&
             symbol.procedureKind != ProceduralBlockKind::Always) ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        collectEdgeUses(symbol.getBody().as<TimedStatement>().timing, seenEdges, diags,
                        symbol.location);
    }
};

} // namespace starc021431b_structural_guideline

using namespace starc021431b_structural_guideline;

class STARC021431bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021431bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021431bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "do not use both positive and negative edges of the same signal in one module"; }
    std::string name() const override { return "STARC021431bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Avoids using both positive and negative edges of the same signal in one module"; }
};

REGISTER(STARC021431bStructuralGuideline, STARC021431bStructuralGuideline, TidyKind::Style)
