// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w424_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        bool found = false;
        SourceLocation location = symbol.location;
        symbol.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            if (found)
                return;

            auto* value = getBaseValueSymbol(expr.left());
            if (!value || isDeclaredInsideSubroutine(*value, symbol))
                return;

            found = true;
            location = getExpressionSourceLocation(expr.left()).value_or(expr.sourceRange.start());
        }));

        if (found)
            diags.add(diag::LintW424StructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w424_structural_guideline

using namespace lint_w424_structural_guideline;

class LintW424StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW424StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW424StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a function or a sub-program does not sets a global signal/variable";
    }
    std::string name() const override { return "LintW424StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a function or a sub-program does not sets a global signal/variable";
    }
};

REGISTER(LintW424StructuralGuideline, LintW424StructuralGuideline, TidyKind::Style)
