// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022362a_reset_and_register_semantics {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (timed.timing.kind != TimingControlKind::EventList)
            return;

        size_t edgeEventCount = 0;
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                edgeEventCount++;
            }
        }

        if (edgeEventCount > 2)
            diags.add(diag::STARC022362aResetAndRegisterSemantics, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022362a_reset_and_register_semantics

using namespace starc022362a_reset_and_register_semantics;

class STARC022362aResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022362aResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022362aResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Multiple sets/resets should not be used in an always block. (Verilog) Asynchronous reset descript...";
    }
    std::string name() const override { return "STARC022362aResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Multiple sets/resets should not be used in an always block. (Verilog) Asynchronous reset descript...";
    }
};

REGISTER(STARC022362aResetAndRegisterSemantics, STARC022362aResetAndRegisterSemantics, TidyKind::Synthesis)
