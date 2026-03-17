// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022331_structural_guideline {

static size_t countEdgeSensitiveEvents(const TimedStatement& timed) {
    size_t count = 0;

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        if (timed.timing.as<SignalEventControl>().edge != EdgeKind::None)
            count++;
        return count;
    }

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                count++;
            }
        }
    }

    return count;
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
        if (countEdgeSensitiveEvents(timed) >= 2)
            diags.add(diag::STARC022331StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022331_structural_guideline

using namespace starc022331_structural_guideline;

class STARC022331StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022331StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022331StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use multiple edge-sensitive events in a single always block";
    }
    std::string name() const override { return "STARC022331StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use multiple edge-sensitive events in a single always block";
    }
};

REGISTER(STARC022331StructuralGuideline, STARC022331StructuralGuideline, TidyKind::Style)
