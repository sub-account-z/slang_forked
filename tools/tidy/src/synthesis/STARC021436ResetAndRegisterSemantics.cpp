// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021436_reset_and_register_semantics {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        const SignalEventControl* clockEvent = nullptr;

        auto noteClockEvent = [&](const SignalEventControl& control) {
            if (!clockEvent)
                clockEvent = &control;
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            noteClockEvent(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent) {
                    noteClockEvent(event->as<SignalEventControl>());
                    break;
                }
            }
        }

        if (!clockEvent)
            return;

        if (clockEvent->edge == EdgeKind::NegEdge || clockEvent->edge == EdgeKind::BothEdges)
            diags.add(diag::STARC021436ResetAndRegisterSemantics, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021436_reset_and_register_semantics

using namespace starc021436_reset_and_register_semantics;

class STARC021436ResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021436ResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021436ResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use Flip-Flops with inverted edges";
    }
    std::string name() const override { return "STARC021436ResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use Flip-Flops with inverted edges";
    }
};

REGISTER(STARC021436ResetAndRegisterSemantics, STARC021436ResetAndRegisterSemantics, TidyKind::Synthesis)
