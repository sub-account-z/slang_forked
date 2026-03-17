// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/ValueSymbol.h"

#include <set>

using namespace slang;
using namespace slang::ast;

namespace lint_w422_multiple_clocks_in_event_control {

static int countPosedgeTokens(const syntax::SyntaxNode& syntax) {
    int posEdgeCount = 0;
    for (auto it = syntax.tokens_begin(); it != syntax.tokens_end(); ++it) {
        if (it->kind == parsing::TokenKind::PosEdgeKeyword)
            posEdgeCount++;
    }
    return posEdgeCount;
}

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

static std::set<const ValueSymbol*> collectAsyncSignals(const Statement& stmt) {
    std::set<const ValueSymbol*> result;
    const ConditionalStatement* current = getTopConditional(stmt);
    while (current) {
        for (auto& condition : current->conditions) {
            if (!condition.expr)
                continue;

            if (auto* symbol = getConditionSymbol(*condition.expr))
                result.insert(symbol);
        }

        current = current->ifFalse ? current->ifFalse->as_if<ConditionalStatement>() : nullptr;
    }
    return result;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;
        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed) {
            if (body.bad()) {
                if (auto* syntax = symbol.getSyntax(); syntax && countPosedgeTokens(*syntax) > 1)
                    diags.add(diag::LintW422MultipleClocksInEventControl, symbol.location);
            }
            return;
        }

        auto& timed = body.as<TimedStatement>();
        auto asyncSignals = collectAsyncSignals(timed.stmt);

        // Count posedge events in sensitivity list
        std::vector<const SignalEventControl*> events;
        if (timed.timing.kind == TimingControlKind::SignalEvent)
            events.push_back(&timed.timing.as<SignalEventControl>());
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events)
                if (ev->kind == TimingControlKind::SignalEvent)
                    events.push_back(&ev->as<SignalEventControl>());
        }
        int posEdgeCount = 0;
        for (auto* ev : events) {
            if (ev->edge != EdgeKind::PosEdge)
                continue;

            auto* symbolRef = getBaseValueSymbol(ev->expr);
            if (symbolRef && asyncSignals.count(symbolRef))
                continue;

            posEdgeCount++;
        }
        if (posEdgeCount > 1)
            diags.add(diag::LintW422MultipleClocksInEventControl, symbol.location);
    }
};

} // namespace lint_w422_multiple_clocks_in_event_control

using namespace lint_w422_multiple_clocks_in_event_control;

class LintW422MultipleClocksInEventControl : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW422MultipleClocksInEventControl(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW422MultipleClocksInEventControl; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Unsynthesizable block or process: event control has more than one clock";
    }
    std::string name() const override { return "LintW422MultipleClocksInEventControl"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Unsynthesizable block or process: event control has more than one clock";
    }
};

REGISTER(LintW422MultipleClocksInEventControl, LintW422MultipleClocksInEventControl, TidyKind::Synthesis)
