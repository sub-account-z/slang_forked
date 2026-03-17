// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#pragma once

#include "ASTHelperVisitors.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/diagnostics/Diagnostics.h"

#include <set>

namespace slang::tidy {

inline const ast::ValueSymbol* getClockingBaseValueSymbol(const ast::Expression& expr) {
    using namespace ast;

    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getClockingBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getClockingBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getClockingBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

inline const ast::ConditionalStatement* getTopConditional(const ast::Statement& stmt) {
    using namespace ast;

    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

inline const ast::ValueSymbol* getConditionSymbol(const ast::Expression& expr) {
    using namespace ast;

    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* unary = unwrapped.as_if<UnaryExpression>())
        return getClockingBaseValueSymbol(unary->operand());
    return getClockingBaseValueSymbol(unwrapped);
}

inline std::set<const ast::ValueSymbol*> collectAsyncSignals(const ast::Statement& stmt) {
    std::set<const ast::ValueSymbol*> result;
    const ast::ConditionalStatement* current = getTopConditional(stmt);
    while (current) {
        for (auto& condition : current->conditions) {
            if (!condition.expr)
                continue;

            if (auto* symbol = getConditionSymbol(*condition.expr))
                result.insert(symbol);
        }

        current = current->ifFalse ? current->ifFalse->as_if<ast::ConditionalStatement>() : nullptr;
    }
    return result;
}

struct MultipleClockEdgesVisitor : TidyVisitor,
                                  ast::ASTVisitor<MultipleClockEdgesVisitor, true, true, false,
                                                   true> {
    explicit MultipleClockEdgesVisitor(Diagnostics& diagnostics, DiagCode diagCode) :
        TidyVisitor(diagnostics), diagCode(diagCode) {}

    void handle(const ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        using namespace ast;

        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        auto asyncSignals = collectAsyncSignals(timed.stmt);

        int posedgeCount = 0;
        int negedgeCount = 0;
        auto noteEvent = [&](const SignalEventControl& event) {
            if (event.edge != EdgeKind::PosEdge && event.edge != EdgeKind::NegEdge)
                return;

            auto* symbolRef = getClockingBaseValueSymbol(event.expr);
            if (symbolRef && asyncSignals.count(symbolRef))
                return;

            if (event.edge == EdgeKind::PosEdge)
                posedgeCount++;
            else
                negedgeCount++;
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            noteEvent(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    noteEvent(event->as<SignalEventControl>());
            }
        }

        if (posedgeCount > 1 || negedgeCount > 1)
            diags.add(diagCode, symbol.location);
    }

    void handle(const ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

private:
    const DiagCode diagCode;
};

} // namespace slang::tidy