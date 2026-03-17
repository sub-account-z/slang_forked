// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/TimingControl.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"

#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w127_structural_guideline {

static bool containsUnknownBits(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (value[(int32_t)index].isUnknown())
            return true;
    }

    return false;
}

struct UnknownLiteralFinder : ASTVisitor<UnknownLiteralFinder, false, true> {
    bool found = false;

    void handle(const IntegerLiteral& lit) {
        found = containsUnknownBits(lit.getValue());
    }

    void handle(const UnbasedUnsizedIntegerLiteral& lit) {
        found = lit.getLiteralValue().isUnknown();
    }
};

static bool containsXorZ(const Expression& expr) {
    UnknownLiteralFinder finder;
    expr.visit(finder);
    return finder.found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void checkExpr(const Expression& expr, SourceLocation location) {
        if (containsXorZ(expr))
            diags.add(diag::LintW127StructuralGuideline, location);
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

} // namespace lint_w127_structural_guideline

using namespace lint_w127_structural_guideline;

class LintW127StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW127StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW127StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Delay values should not contain X (unknown value) or Z (high-impedance state)";
    }
    std::string name() const override { return "LintW127StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Delay values should not contain X (unknown value) or Z (high-impedance state)";
    }
};

REGISTER(LintW127StructuralGuideline, LintW127StructuralGuideline, TidyKind::Style)
