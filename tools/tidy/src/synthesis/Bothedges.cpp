// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace bothedges {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        // Collect all signal events from the timing control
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

        // Check if any signal has both posedge and negedge
        std::map<const Symbol*, std::set<EdgeKind>> signalEdges;
        for (auto* ev : events) {
            if (ev->edge == EdgeKind::None)
                continue;
            if (auto* sym = ev->expr.getSymbolReference())
                signalEdges[sym].insert(ev->edge);
        }
        for (auto& [sym, edges] : signalEdges) {
            if (edges.count(EdgeKind::PosEdge) && edges.count(EdgeKind::NegEdge)) {
                diags.add(diag::Bothedges, symbol.location);
                return;
            }
        }
    }
};

} // namespace bothedges

using namespace bothedges;

class Bothedges : public TidyCheck {
public:
    [[maybe_unused]] explicit Bothedges(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::Bothedges; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the variable whose both the edges are used in an event control list";
    }
    std::string name() const override { return "Bothedges"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the variable whose both the edges are used in an event control list";
    }
};

REGISTER(Bothedges, Bothedges, TidyKind::Synthesis)
