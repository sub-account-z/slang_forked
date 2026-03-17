// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc021321a_structural_guideline {

static bool isResetName(std::string_view name) {
    return name.find("rst") != std::string_view::npos ||
           name.find("reset") != std::string_view::npos;
}

static bool isGatingOperator(BinaryOperator op) {
    return op == BinaryOperator::BinaryAnd || op == BinaryOperator::BinaryOr ||
           op == BinaryOperator::BinaryXor;
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (AssignmentExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<AssignmentExpression>().left());

    if (ConversionExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ConversionExpression>().operand());

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isGatedLogicExpr(const Expression& expr) {
    if (ConversionExpression::isKind(expr.kind))
        return isGatedLogicExpr(expr.as<ConversionExpression>().operand());

    if (BinaryExpression::isKind(expr.kind))
        return isGatingOperator(expr.as<BinaryExpression>().op);

    if (!ValueExpressionBase::isKind(expr.kind))
        return false;

    auto& value = expr.as<ValueExpressionBase>().symbol;
    if (auto* initializer = value.getInitializer())
        return isGatedLogicExpr(*initializer);

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> gatedResetSignals;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void noteGatedReset(const ValueSymbol& symbol, const Expression& expr) {
        if (isResetName(symbol.name) && isGatedLogicExpr(expr))
            gatedResetSignals.emplace(&symbol);
    }

    void handle(const VariableSymbol& symbol) {
        if (auto* initializer = symbol.getInitializer())
            noteGatedReset(symbol, *initializer);
    }

    void handle(const NetSymbol& symbol) {
        if (auto* initializer = symbol.getInitializer())
            noteGatedReset(symbol, *initializer);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* lhs = getBaseValueSymbol(assignment->left());
        if (lhs)
            noteGatedReset(*lhs, assignment->right());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto checkReset = [&](const SignalEventControl& control) {
            if (control.edge != EdgeKind::PosEdge && control.edge != EdgeKind::NegEdge)
                return;

            if (isGatedLogicExpr(control.expr)) {
                diags.add(diag::STARC021321aStructuralGuideline, control.expr.sourceRange.start());
                return;
            }

            auto* resetSignal = getBaseValueSymbol(control.expr);
            if (resetSignal && gatedResetSignals.count(resetSignal))
                diags.add(diag::STARC021321aStructuralGuideline, control.expr.sourceRange.start());
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            checkReset(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    checkReset(event->as<SignalEventControl>());
            }
        }
    }
};

} // namespace starc021321a_structural_guideline

using namespace starc021321a_structural_guideline;

class STARC021321aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021321aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021321aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not gate asynchronous reset signals before using them in sequential event controls";
    }
    std::string name() const override { return "STARC021321aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects gated reset expressions and gated reset nets in always_ff sensitivity lists";
    }
};

REGISTER(STARC021321aStructuralGuideline, STARC021321aStructuralGuideline, TidyKind::Style)
