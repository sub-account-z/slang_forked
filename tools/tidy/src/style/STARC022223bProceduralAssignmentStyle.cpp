// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022223b_procedural_assignment_style {

static void reportBareAlways(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC022223bProceduralAssignmentStyle, location);
}

static bool isBareAlwaysBlock(const ProceduralBlockSymbol& symbol) {
    if (symbol.procedureKind != ProceduralBlockKind::Always)
        return false;

    auto& body = symbol.getBody();
    if (body.kind != StatementKind::Timed)
        return true;

    auto timingKind = body.as<TimedStatement>().timing.kind;
    return timingKind != TimingControlKind::SignalEvent &&
           timingKind != TimingControlKind::EventList;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isBareAlwaysBlock(symbol))
            reportBareAlways(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022223b_procedural_assignment_style

using namespace starc022223b_procedural_assignment_style;

class STARC022223bProceduralAssignmentStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022223bProceduralAssignmentStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022223bProceduralAssignmentStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "At least one event expression must be described for an always construct";
    }
    std::string name() const override { return "STARC022223bProceduralAssignmentStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "At least one event expression must be described for an always construct";
    }
};

REGISTER(STARC022223bProceduralAssignmentStyle, STARC022223bProceduralAssignmentStyle, TidyKind::Style)
