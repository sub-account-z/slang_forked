// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace un_constr_loop {

static void reportUnconstrainedLoop(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::UnConstrLoop, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::WhileLoopStatement& stmt) {
        reportUnconstrainedLoop(diags, stmt.sourceRange.start());
    }

    void handle(const slang::ast::ForeverLoopStatement& stmt) {
        reportUnconstrainedLoop(diags, stmt.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace un_constr_loop

using namespace un_constr_loop;

class UnConstrLoop : public TidyCheck {
public:
    [[maybe_unused]] explicit UnConstrLoop(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::UnConstrLoop; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Number of iterations in <for | while> -loop exceeds max limit (Verilog) Unconstrained loops shoul...";
    }
    std::string name() const override { return "UnConstrLoop"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Number of iterations in <for | while> -loop exceeds max limit (Verilog) Unconstrained loops shoul...";
    }
};

REGISTER(UnConstrLoop, UnConstrLoop, TidyKind::Synthesis)
