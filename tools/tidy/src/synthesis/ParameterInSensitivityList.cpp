// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace parameter_in_sensitivity_list {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto checkEvent = [&](const SignalEventControl& event) {
            if (auto* ref = event.expr.getSymbolReference(); ref &&
                (ref->kind == SymbolKind::Parameter || ref->kind == SymbolKind::TypeParameter)) {
                diags.add(diag::ParameterInSensitivityList, event.expr.sourceRange.start());
                return true;
            }
            return false;
        };

        auto& timed = body.as<TimedStatement>();
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            checkEvent(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events) {
                if (ev->kind == TimingControlKind::SignalEvent &&
                    checkEvent(ev->as<SignalEventControl>())) {
                    return;
                }
            }
        }
    }
};

} // namespace parameter_in_sensitivity_list

using namespace parameter_in_sensitivity_list;

class ParameterInSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit ParameterInSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ParameterInSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Always block uses parameters in the sensitivity list"; }
    std::string name() const override { return "ParameterInSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Always block uses parameters in the sensitivity list"; }
};

REGISTER(ParameterInSensitivityList, ParameterInSensitivityList, TidyKind::Synthesis)
