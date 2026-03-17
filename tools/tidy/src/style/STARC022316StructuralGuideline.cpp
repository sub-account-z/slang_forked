// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022316_structural_guideline {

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

static bool isNegatedResetCondition(const Expression& expr, const ValueSymbol& resetSignal) {
    if (UnaryExpression::isKind(expr.kind)) {
        auto& unary = expr.as<UnaryExpression>();
        if (unary.op == UnaryOperator::LogicalNot || unary.op == UnaryOperator::BitwiseNot) {
            auto* symbol = getBaseValueSymbol(unary.operand());
            return symbol == &resetSignal;
        }
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        if (timed.timing.kind != TimingControlKind::EventList)
            return;

        const SignalEventControl* resetEvent = nullptr;
        const SignalEventControl* clockEvent = nullptr;
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind != TimingControlKind::SignalEvent)
                continue;

            auto& signalEvent = event->as<SignalEventControl>();
            if (signalEvent.edge == EdgeKind::PosEdge || signalEvent.edge == EdgeKind::NegEdge) {
                if (!clockEvent)
                    clockEvent = &signalEvent;
                else if (!resetEvent)
                    resetEvent = &signalEvent;
            }
        }

        if (!resetEvent)
            return;

        auto* resetSignal = getBaseValueSymbol(resetEvent->expr);
        if (!resetSignal || timed.stmt.kind != StatementKind::Conditional)
            return;

        auto& stmt = timed.stmt.as<ConditionalStatement>();
        if (stmt.conditions.empty() || !stmt.conditions[0].expr)
            return;

        auto& resetCond = *stmt.conditions[0].expr;
        bool wrongPolarity = false;
        if (resetEvent->edge == EdgeKind::NegEdge)
            wrongPolarity = !isNegatedResetCondition(resetCond, *resetSignal);
        else {
            auto* condSignal = getBaseValueSymbol(resetCond);
            wrongPolarity = condSignal != resetSignal;
        }

        if (wrongPolarity)
            diags.add(diag::STARC022316StructuralGuideline, resetCond.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022316_structural_guideline

using namespace starc022316_structural_guideline;

class STARC022316StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022316StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022316StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Asynchronous reset condition polarity must match the reset edge in the event control";
    }
    std::string name() const override { return "STARC022316StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Checks that asynchronous reset edge and condition polarity agree";
    }
};

REGISTER(STARC022316StructuralGuideline, STARC022316StructuralGuideline, TidyKind::Style)
