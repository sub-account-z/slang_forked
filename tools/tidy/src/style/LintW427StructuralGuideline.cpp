// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w427_structural_guideline {

static bool isDeclaredInsideTask(const ValueSymbol& value, const SubroutineSymbol& task) {
    auto* scope = value.getParentScope();
    while (scope) {
        auto& scopeSymbol = scope->asSymbol();
        if (&scopeSymbol == &task)
            return true;
        scope = scopeSymbol.getParentScope();
    }
    return false;
}

struct TaskReadVisitor : ASTVisitor<TaskReadVisitor, true, true, false, true> {
    const SubroutineSymbol& task;
    bool found = false;
    bool inLhs = false;
    SourceLocation location;

    explicit TaskReadVisitor(const SubroutineSymbol& task) : task(task) {}

    void handle(const AssignmentExpression& expr) {
        auto prev = inLhs;
        inLhs = true;
        expr.left().visit(*this);
        inLhs = false;
        expr.right().visit(*this);
        inLhs = prev;
    }

    void handle(const NamedValueExpression& expr) {
        if (found || inLhs)
            return;

        auto* symbol = expr.getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (!value || isDeclaredInsideTask(*value, task))
            return;

        found = true;
        location = expr.sourceRange.start();
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Task)
            return;

        TaskReadVisitor visitor(symbol);
        symbol.visitStmts(visitor);
        if (visitor.found)
            diags.add(diag::LintW427StructuralGuideline, visitor.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w427_structural_guideline

using namespace lint_w427_structural_guideline;

class LintW427StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW427StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW427StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a task does not uses a global variable";
    }
    std::string name() const override { return "LintW427StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a task does not uses a global variable";
    }
};

REGISTER(LintW427StructuralGuideline, LintW427StructuralGuideline, TidyKind::Style)
