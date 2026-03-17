// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

#include <vector>

using namespace slang;
using namespace slang::ast;

namespace clock_signal_in_sensitivity_list {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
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

        if (events.size() <= 2)
            return;

        diags.add(diag::ClockSignalInSensitivityList, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace clock_signal_in_sensitivity_list

using namespace clock_signal_in_sensitivity_list;

class ClockSignalInSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit ClockSignalInSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ClockSignalInSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signal other than clock [or reset] should not be in the sensitivity list of a sequential always/p...";
    }
    std::string name() const override { return "ClockSignalInSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Signal other than clock [or reset] should not be in the sensitivity list of a sequential always/p...";
    }
};

REGISTER(ClockSignalInSensitivityList, ClockSignalInSensitivityList, TidyKind::Synthesis)
