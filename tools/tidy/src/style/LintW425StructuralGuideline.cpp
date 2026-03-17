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

namespace lint_w425_structural_guideline {

static bool isDeclaredInsideSubroutine(const ValueSymbol& value, const SubroutineSymbol& subroutine) {
    auto* scope = value.getParentScope();
    while (scope) {
        auto& scopeSymbol = scope->asSymbol();
        if (&scopeSymbol == &subroutine)
            return true;
        scope = scopeSymbol.getParentScope();
    }
    return false;
}

struct FunctionReadVisitor : ASTVisitor<FunctionReadVisitor, true, true, false, true> {
    const SubroutineSymbol& function;
    bool found = false;
    bool inLhs = false;
    SourceLocation location;

    explicit FunctionReadVisitor(const SubroutineSymbol& function) : function(function) {}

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
        if (!value || isDeclaredInsideSubroutine(*value, function))
            return;

        found = true;
        location = expr.sourceRange.start();
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        FunctionReadVisitor visitor(symbol);
        symbol.visitStmts(visitor);
        if (visitor.found)
            diags.add(diag::LintW425StructuralGuideline, visitor.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w425_structural_guideline

using namespace lint_w425_structural_guideline;

class LintW425StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW425StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW425StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a function or a sub-program does not uses a global signal/variable";
    }
    std::string name() const override { return "LintW425StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a function or a sub-program does not uses a global signal/variable";
    }
};

REGISTER(LintW425StructuralGuideline, LintW425StructuralGuideline, TidyKind::Style)
