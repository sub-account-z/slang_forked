// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022223a_suspicious_sensitivity_list {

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

        if (edgeEventCount > 1)
            diags.add(diag::STARC022223aSuspiciousSensitivityList, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022223a_suspicious_sensitivity_list

using namespace starc022223a_suspicious_sensitivity_list;

class STARC022223aSuspiciousSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022223aSuspiciousSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022223aSuspiciousSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Multiple event Expressions should not be described with always constructs. (Verilog) Do not use w...";
    }
    std::string name() const override { return "STARC022223aSuspiciousSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Multiple event Expressions should not be described with always constructs. (Verilog) Do not use w...";
    }
};

REGISTER(STARC022223aSuspiciousSensitivityList, STARC022223aSuspiciousSensitivityList, TidyKind::Synthesis)
