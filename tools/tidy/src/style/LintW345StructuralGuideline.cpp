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

namespace lint_w345_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Task)
            return;

        bool found = false;
        SourceLocation location = symbol.location;
        symbol.visitStmts(makeVisitor([&](auto&, const TimedStatement& stmt) {
            if (found)
                return;

            if (stmt.timing.kind == TimingControlKind::SignalEvent ||
                stmt.timing.kind == TimingControlKind::EventList) {
                found = true;
                location = stmt.sourceRange.start();
            }
        }));

        if (found)
            diags.add(diag::LintW345StructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w345_structural_guideline

using namespace lint_w345_structural_guideline;

class LintW345StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW345StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW345StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Presence of an event control in a task or procedure body may not be synthesizable";
    }
    std::string name() const override { return "LintW345StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Presence of an event control in a task or procedure body may not be synthesizable";
    }
};

REGISTER(LintW345StructuralGuideline, LintW345StructuralGuideline, TidyKind::Style)
