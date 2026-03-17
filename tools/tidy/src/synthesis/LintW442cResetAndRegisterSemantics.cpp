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
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w442c_reset_and_register_semantics {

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

static SmallVector<const ValueSymbol*> collectAsyncSignals(const TimedStatement& timed) {
    SmallVector<const ValueSymbol*> result;
    if (timed.timing.kind != TimingControlKind::EventList)
        return result;

    for (auto* event : timed.timing.as<EventListControl>().events) {
        if (event->kind != TimingControlKind::SignalEvent)
            continue;

        auto& signalEvent = event->as<SignalEventControl>();
        if (signalEvent.edge == EdgeKind::None)
            continue;

        auto* signal = getBaseValueSymbol(signalEvent.expr);
        if (!signal)
            continue;

        result.push_back(signal);
    }

    return result;
}

static bool getAllowedResetConditionSymbol(const Expression& expr, const ValueSymbol*& symbol) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* base = getBaseValueSymbol(unwrapped)) {
        symbol = base;
        return true;
    }

    auto* unary = unwrapped.as_if<UnaryExpression>();
    if (!unary)
        return false;

    if (unary->op != UnaryOperator::LogicalNot && unary->op != UnaryOperator::BitwiseNot)
        return false;

    symbol = getBaseValueSymbol(unary->operand());
    return symbol != nullptr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        auto asyncSignals = collectAsyncSignals(timed);
        if (asyncSignals.empty())
            return;

        auto* conditional = getTopConditional(timed.stmt);
        if (!conditional || conditional->conditions.empty() || !conditional->conditions[0].expr) {
            diags.add(diag::LintW442cResetAndRegisterSemantics, symbol.location);
            return;
        }

        const ValueSymbol* resetSymbol = nullptr;
        if (!getAllowedResetConditionSymbol(*conditional->conditions[0].expr, resetSymbol)) {
            diags.add(diag::LintW442cResetAndRegisterSemantics,
                      conditional->conditions[0].expr->sourceRange.start());
            return;
        }

        bool matchedAsyncSignal = false;
        for (auto* asyncSignal : asyncSignals) {
            if (asyncSignal == resetSymbol) {
                matchedAsyncSignal = true;
                break;
            }
        }

        if (!matchedAsyncSignal) {
            diags.add(diag::LintW442cResetAndRegisterSemantics,
                      conditional->conditions[0].expr->sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w442c_reset_and_register_semantics

using namespace lint_w442c_reset_and_register_semantics;

class LintW442cResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW442cResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW442cResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that the unsynthesizable reset sequence are modified only by ! or ~ in the if condition";
    }
    std::string name() const override { return "LintW442cResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that the unsynthesizable reset sequence are modified only by ! or ~ in the if condition";
    }
};

REGISTER(LintW442cResetAndRegisterSemantics, LintW442cResetAndRegisterSemantics, TidyKind::Synthesis)
