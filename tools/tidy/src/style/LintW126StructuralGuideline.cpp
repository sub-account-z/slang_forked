// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w126_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void checkExpr(const Expression& expr, SourceLocation location) {
        if (expr.type->isFloating())
            diags.add(diag::LintW126StructuralGuideline, location);
    }

    void handle(const DelayControl& control) { checkExpr(control.expr, control.sourceRange.start()); }

    void handle(const Delay3Control& control) {
        checkExpr(control.expr1, control.sourceRange.start());
        if (control.expr2)
            checkExpr(*control.expr2, control.sourceRange.start());
        if (control.expr3)
            checkExpr(*control.expr3, control.sourceRange.start());
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* delay = symbol.getDelay();
        if (!delay)
            return;
        if (delay->kind == TimingControlKind::Delay)
            handle(delay->as<DelayControl>());
        else if (delay->kind == TimingControlKind::Delay3)
            handle(delay->as<Delay3Control>());
    }

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* delay = symbol.getDelay();
        if (!delay)
            return;
        if (delay->kind == TimingControlKind::Delay)
            handle(delay->as<DelayControl>());
        else if (delay->kind == TimingControlKind::Delay3)
            handle(delay->as<Delay3Control>());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w126_structural_guideline

using namespace lint_w126_structural_guideline;

class LintW126StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW126StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW126StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use non-integer delays";
    }
    std::string name() const override { return "LintW126StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use non-integer delays";
    }
};

REGISTER(LintW126StructuralGuideline, LintW126StructuralGuideline, TidyKind::Style)
