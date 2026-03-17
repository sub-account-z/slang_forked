// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace sensitivity_list_repeat {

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

        std::unordered_set<std::string_view> seenNames;
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind != TimingControlKind::SignalEvent)
                continue;

            auto& event = ev->as<SignalEventControl>();
            if (auto* ref = event.expr.getSymbolReference(); ref) {
                if (!seenNames.emplace(ref->name).second) {
                    diags.add(diag::SensitivityListRepeat, event.expr.sourceRange.start());
                    return;
                }
            }
        }
    }
};

} // namespace sensitivity_list_repeat

using namespace sensitivity_list_repeat;

class SensitivityListRepeat : public TidyCheck {
public:
    [[maybe_unused]] explicit SensitivityListRepeat(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SensitivityListRepeat; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "A signal is repeated multiple times in the sensitivity list"; }
    std::string name() const override { return "SensitivityListRepeat"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "A signal is repeated multiple times in the sensitivity list"; }
};

REGISTER(SensitivityListRepeat, SensitivityListRepeat, TidyKind::Synthesis)
