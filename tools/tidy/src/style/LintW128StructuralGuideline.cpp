// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w128_structural_guideline {

static bool isNegativeExpr(const Expression& expr) {
    if (UnaryExpression::isKind(expr.kind)) {
        const auto& unary = expr.as<UnaryExpression>();
        if (unary.op == UnaryOperator::Minus && IntegerLiteral::isKind(unary.operand().kind))
            return true;
    }

    if (NamedValueExpression::isKind(expr.kind)) {
        auto* symbol = expr.as<NamedValueExpression>().getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (value && value->getInitializer())
            return isNegativeExpr(*value->getInitializer());
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const DelayControl& control) {
        if (isNegativeExpr(control.expr))
            diags.add(diag::LintW128StructuralGuideline, control.sourceRange.start());
    }

    void handle(const Delay3Control& control) {
        if (isNegativeExpr(control.expr1) ||
            (control.expr2 && isNegativeExpr(*control.expr2)) ||
            (control.expr3 && isNegativeExpr(*control.expr3))) {
            diags.add(diag::LintW128StructuralGuideline, control.sourceRange.start());
        }
    }

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (auto* delay = symbol.getDelay(); delay && delay->kind == TimingControlKind::Delay)
            handle(delay->as<DelayControl>());
        else if (auto* delay3 = symbol.getDelay(); delay3 && delay3->kind == TimingControlKind::Delay3)
            handle(delay3->as<Delay3Control>());
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (auto* delay = symbol.getDelay(); delay && delay->kind == TimingControlKind::Delay)
            handle(delay->as<DelayControl>());
        else if (auto* delay3 = symbol.getDelay(); delay3 && delay3->kind == TimingControlKind::Delay3)
            handle(delay3->as<Delay3Control>());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w128_structural_guideline

using namespace lint_w128_structural_guideline;

class LintW128StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW128StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW128StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Avoid using negative delays";
    }
    std::string name() const override { return "LintW128StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Avoid using negative delays";
    }
};

REGISTER(LintW128StructuralGuideline, LintW128StructuralGuideline, TidyKind::Style)
