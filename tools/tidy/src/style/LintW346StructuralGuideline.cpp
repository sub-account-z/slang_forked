// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w346_structural_guideline {
struct EventControlVisitor : ASTVisitor<EventControlVisitor, true, true, false, true> {
    Diagnostics& diags;
    bool seenEventControl = false;
    bool diagnosed = false;

    explicit EventControlVisitor(Diagnostics& diags) : diags(diags) {}

    void handle(const TimedStatement& stmt) {
        auto kind = stmt.timing.kind;
        if (kind != TimingControlKind::SignalEvent && kind != TimingControlKind::EventList)
            return;

        if (seenEventControl && !diagnosed) {
            diagnosed = true;
            diags.add(diag::LintW346StructuralGuideline, stmt.sourceRange.start());
        }

        seenEventControl = true;
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Task)
            return;

        EventControlVisitor visitor(diags);
        symbol.visitStmts(visitor);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w346_structural_guideline

using namespace lint_w346_structural_guideline;

class LintW346StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW346StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW346StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Task may be unsynthesizable because it contains multiple event controls";
    }
    std::string name() const override { return "LintW346StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Task may be unsynthesizable because it contains multiple event controls";
    }
};

REGISTER(LintW346StructuralGuideline, LintW346StructuralGuideline, TidyKind::Style)
