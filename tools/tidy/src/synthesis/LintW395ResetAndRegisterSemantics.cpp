// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <set>

using namespace slang;
using namespace slang::ast;

namespace lint_w395_reset_and_register_semantics {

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

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

static const ValueSymbol* getConditionSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* unary = unwrapped.as_if<UnaryExpression>())
        return getBaseValueSymbol(unary->operand());
    return getBaseValueSymbol(unwrapped);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& block) {
        NEEDS_SKIP_SYMBOL(block)
        if (block.procedureKind != ProceduralBlockKind::Always &&
            block.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = block.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();

        std::set<const ValueSymbol*> edgeSignals;
        auto addEdgeSignal = [&](const SignalEventControl& event) {
            if (event.edge != EdgeKind::PosEdge && event.edge != EdgeKind::NegEdge)
                return;

            if (auto* symbol = getBaseValueSymbol(event.expr))
                edgeSignals.insert(symbol);
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            addEdgeSignal(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events) {
                if (ev->kind == TimingControlKind::SignalEvent)
                    addEdgeSignal(ev->as<SignalEventControl>());
            }
        }

        if (edgeSignals.size() < 2)
            return;

        auto* conditional = getTopConditional(timed.stmt);
        if (!conditional)
            return;

        std::set<const ValueSymbol*> asyncResetSignals;
        const ConditionalStatement* current = conditional;
        while (current) {
            for (auto& condition : current->conditions) {
                if (!condition.expr)
                    continue;

                if (auto* symbol = getConditionSymbol(*condition.expr);
                    symbol && edgeSignals.contains(symbol)) {
                    asyncResetSignals.insert(symbol);
                }
            }

            current = current->ifFalse ? current->ifFalse->as_if<ConditionalStatement>() : nullptr;
        }

        if (asyncResetSignals.size() > 1)
            diags.add(diag::LintW395ResetAndRegisterSemantics, block.location);
    }
};

} // namespace lint_w395_reset_and_register_semantics

using namespace lint_w395_reset_and_register_semantics;

class LintW395ResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW395ResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW395ResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Multiple asynchronous resets or sets in a process or always may not be synthesizable";
    }
    std::string name() const override { return "LintW395ResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Multiple asynchronous resets or sets in a process or always may not be synthesizable";
    }
};

REGISTER(LintW395ResetAndRegisterSemantics, LintW395ResetAndRegisterSemantics, TidyKind::Synthesis)
