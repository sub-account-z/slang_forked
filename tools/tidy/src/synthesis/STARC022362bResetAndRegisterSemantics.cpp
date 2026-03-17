// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022362b_reset_and_register_semantics {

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
        if (timed.timing.kind != TimingControlKind::EventList)
            return;

        bool skippedClock = false;
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind != TimingControlKind::SignalEvent)
                continue;

            auto& signalEvent = event->as<SignalEventControl>();
            if (signalEvent.edge == EdgeKind::None)
                continue;

            if (!skippedClock) {
                skippedClock = true;
                continue;
            }

            if (signalEvent.edge != EdgeKind::NegEdge) {
                diags.add(diag::STARC022362bResetAndRegisterSemantics, signalEvent.expr.sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022362b_reset_and_register_semantics

using namespace starc022362b_reset_and_register_semantics;

class STARC022362bResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022362bResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022362bResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Asynchronous reset description should use negedge only. (Verilog) Multiple asynchronous resets sh...";
    }
    std::string name() const override { return "STARC022362bResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Asynchronous reset description should use negedge only. (Verilog) Multiple asynchronous resets sh...";
    }
};

REGISTER(STARC022362bResetAndRegisterSemantics, STARC022362bResetAndRegisterSemantics, TidyKind::Synthesis)
