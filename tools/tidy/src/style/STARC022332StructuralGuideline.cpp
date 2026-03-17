// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022332_structural_guideline {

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

        std::map<const Symbol*, std::set<EdgeKind>> signalEdges;
        for (auto* ev : events) {
            if (ev->edge == EdgeKind::None)
                continue;
            if (auto* sym = ev->expr.getSymbolReference())
                signalEdges[sym].insert(ev->edge);
        }
        for (auto& [sym, edges] : signalEdges) {
            if (edges.count(EdgeKind::PosEdge) && edges.count(EdgeKind::NegEdge)) {
                diags.add(diag::STARC022332StructuralGuideline, symbol.location);
                return;
            }
        }
    }
};

} // namespace starc022332_structural_guideline

using namespace starc022332_structural_guideline;

class STARC022332StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022332StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022332StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use both positive and negative edges of the same signal in one always block";
    }
    std::string name() const override { return "STARC022332StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects mixed-edge triggering on the same signal in one always block";
    }
};

REGISTER(STARC022332StructuralGuideline, STARC022332StructuralGuideline, TidyKind::Style)
