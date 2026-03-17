// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w449_l_latch_enable_expression {

static const Expression* getLatchEnableExpr(const Statement& stmt) {
    const Statement* current = &stmt;
    while (true) {
        if (current->kind == StatementKind::Timed) {
            current = &current->as<TimedStatement>().stmt;
            continue;
        }

        if (current->kind == StatementKind::Block) {
            auto& block = current->as<BlockStatement>();
            current = &block.body;
            continue;
        }

        if (current->kind == StatementKind::List) {
            auto& list = current->as<StatementList>();
            if (list.list.empty() || !list.list[0])
                return nullptr;
            current = list.list[0];
            continue;
        }

        break;
    }

    auto* conditional = current->as_if<ConditionalStatement>();
    if (!conditional)
        return nullptr;

    while (conditional->ifFalse && conditional->ifFalse->kind == StatementKind::Conditional)
        conditional = &conditional->ifFalse->as<ConditionalStatement>();

    if (conditional->ifFalse)
        return nullptr;

    if (conditional->conditions.empty() || !conditional->conditions[0].expr)
        return nullptr;

    return conditional->conditions[0].expr;
}

static bool hasEdgeSensitiveEvent(const Statement& stmt) {
    auto* timed = stmt.as_if<TimedStatement>();
    if (!timed)
        return false;

    auto hasEdge = [](const TimingControl& timing) {
        if (timing.kind == TimingControlKind::SignalEvent)
            return timing.as<SignalEventControl>().edge != EdgeKind::None;

        if (timing.kind == TimingControlKind::EventList) {
            for (auto* event : timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent &&
                    event->as<SignalEventControl>().edge != EdgeKind::None) {
                    return true;
                }
            }
        }

        return false;
    };

    return hasEdge(timed->timing);
}

static bool isSimpleEnableExpr(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    return ValueExpressionBase::isKind(unwrapped.kind) ||
           ElementSelectExpression::isKind(unwrapped.kind) ||
           RangeSelectExpression::isKind(unwrapped.kind) ||
           MemberAccessExpression::isKind(unwrapped.kind);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysLatch)
            return;

        auto& body = symbol.getBody();
        if (hasEdgeSensitiveEvent(body))
            return;

        auto* latchEnable = getLatchEnableExpr(body);
        if (latchEnable && !isSimpleEnableExpr(*latchEnable))
            diags.add(diag::LintW449LLatchEnableExpression, latchEnable->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w449_l_latch_enable_expression

using namespace lint_w449_l_latch_enable_expression;

class LintW449LLatchEnableExpression : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW449LLatchEnableExpression(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW449LLatchEnableExpression; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Expression used as latch enable may not be synthesizable";
    }
    std::string name() const override { return "LintW449LLatchEnableExpression"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Expression used as latch enable may not be synthesizable";
    }
};

REGISTER(LintW449LLatchEnableExpression, LintW449LLatchEnableExpression, TidyKind::Synthesis)
