// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace no_disable_in_task {

struct DisableVisitor : ASTVisitor<DisableVisitor, true, true, false, true> {
    Diagnostics& diags;

    explicit DisableVisitor(Diagnostics& diags) : diags(diags) {}

    void handle(const DisableStatement& stmt) {
        diags.add(diag::NoDisableInTask, stmt.sourceRange.start());
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Task)
            return;

        DisableVisitor visitor(diags);
        symbol.visitStmts(visitor);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_disable_in_task

using namespace no_disable_in_task;

class NoDisableInTask : public TidyCheck {
public:
    [[maybe_unused]] explicit NoDisableInTask(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoDisableInTask; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Disable statements in tasks may not be synthesizable";
    }
    std::string name() const override { return "NoDisableInTask"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Disable statements in tasks may not be synthesizable";
    }
};

REGISTER(NoDisableInTask, NoDisableInTask, TidyKind::Synthesis)
