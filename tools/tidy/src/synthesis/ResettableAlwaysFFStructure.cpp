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
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace resettable_always_ff_structure {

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

static bool isResetLikeName(std::string_view name) {
    return name.find("rst") != std::string_view::npos || name.find("reset") != std::string_view::npos;
}

static const ValueSymbol* getResetConditionSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (UnaryExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<UnaryExpression>().operand());
    return getBaseValueSymbol(unwrapped);
}

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    const Statement* current = &stmt;
    while (true) {
        if (current->kind == StatementKind::Timed) {
            current = &current->as<TimedStatement>().stmt;
            continue;
        }

        if (current->kind == StatementKind::Block) {
            current = &current->as<BlockStatement>().body;
            continue;
        }

        if (current->kind == StatementKind::List) {
            auto& list = current->as<StatementList>().list;
            if (list.empty() || !list[0])
                return nullptr;
            current = list[0];
            continue;
        }

        break;
    }

    return current->as_if<ConditionalStatement>();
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
        SmallVector<const ValueSymbol*> asyncSignals;

        if (timed.timing.kind == TimingControlKind::EventList) {
            bool skippedClock = false;
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind != TimingControlKind::SignalEvent)
                    continue;

                auto& signalEvent = event->as<SignalEventControl>();
                auto* signal = getBaseValueSymbol(signalEvent.expr);
                if (!signal)
                    continue;

                if (!skippedClock) {
                    skippedClock = true;
                    continue;
                }

                asyncSignals.push_back(signal);
            }
        }

        bool hasAsyncReset = !asyncSignals.empty();
        auto* conditional = getTopConditional(timed.stmt);

        if (hasAsyncReset) {
            if (!conditional || conditional->conditions.empty() || !conditional->ifFalse) {
                diags.add(diag::ResettableAlwaysFFStructure, symbol.location);
                return;
            }

            auto* resetSymbol = getResetConditionSymbol(*conditional->conditions[0].expr);
            bool matchedAsyncSignal = false;
            for (auto* asyncSignal : asyncSignals) {
                if (asyncSignal == resetSymbol) {
                    matchedAsyncSignal = true;
                    break;
                }
            }

            if (!matchedAsyncSignal) {
                diags.add(diag::ResettableAlwaysFFStructure,
                          conditional->conditions[0].expr->sourceRange.start());
            }
            return;
        }

        if (!conditional || conditional->conditions.empty() || !conditional->conditions[0].expr)
            return;

        auto* resetSymbol = getResetConditionSymbol(*conditional->conditions[0].expr);
        if (resetSymbol && isResetLikeName(resetSymbol->name))
            diags.add(diag::ResettableAlwaysFFStructure,
                      conditional->conditions[0].expr->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace resettable_always_ff_structure

using namespace resettable_always_ff_structure;

class ResettableAlwaysFFStructure : public TidyCheck {
public:
    [[maybe_unused]] explicit ResettableAlwaysFFStructure(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ResettableAlwaysFFStructure; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Model resettable flip-flops with an async reset event, a reset branch, and a non-reset update branch";
    }
    std::string name() const override { return "ResettableAlwaysFFStructure"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Require resettable always_ff blocks to include a matching reset branch and a normal data-update branch";
    }
};

REGISTER(ResettableAlwaysFFStructure, ResettableAlwaysFFStructure, TidyKind::Synthesis)
