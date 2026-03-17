// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>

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

namespace lint_w448_reset_and_register_semantics {

struct UsageInfo {
    std::optional<SourceLocation> asyncLocation;
    std::optional<SourceLocation> syncLocation;
};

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

static const ValueSymbol* getResetConditionSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (UnaryExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<UnaryExpression>().operand());
    return getBaseValueSymbol(unwrapped);
}

static std::set<const ValueSymbol*> collectConditionSymbols(const Statement& stmt) {
    std::set<const ValueSymbol*> result;
    auto* conditional = getTopConditional(stmt);
    const ConditionalStatement* current = conditional;
    while (current) {
        for (auto& condition : current->conditions) {
            if (!condition.expr)
                continue;

            if (auto* symbol = getResetConditionSymbol(*condition.expr))
                result.insert(symbol);
        }

        current = current->ifFalse ? current->ifFalse->as_if<ConditionalStatement>() : nullptr;
    }

    return result;
}

static SmallVector<const ValueSymbol*> collectAsyncSignals(const TimedStatement& timed) {
    SmallVector<const ValueSymbol*> result;
    auto conditionSymbols = collectConditionSymbols(timed.stmt);

    auto addIfAsync = [&](const SignalEventControl& signalEvent) {
        if (signalEvent.edge == EdgeKind::None)
            return;

        auto* signal = getBaseValueSymbol(signalEvent.expr);
        if (signal && conditionSymbols.contains(signal))
            result.push_back(signal);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        addIfAsync(timed.timing.as<SignalEventControl>());
        return result;
    }

    if (timed.timing.kind != TimingControlKind::EventList)
        return result;

    for (auto* event : timed.timing.as<EventListControl>().events) {
        if (event->kind != TimingControlKind::SignalEvent)
            continue;

        addIfAsync(event->as<SignalEventControl>());
    }

    return result;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_map<const ValueSymbol*, UsageInfo> usage;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF) {
            return;
        }

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        auto asyncSignals = collectAsyncSignals(timed);
        for (auto* asyncSignal : asyncSignals)
            usage[asyncSignal].asyncLocation = symbol.location;

        if (!asyncSignals.empty())
            return;

        auto* conditional = getTopConditional(timed.stmt);
        if (!conditional || conditional->conditions.empty() || !conditional->conditions[0].expr)
            return;

        if (auto* resetSignal = getResetConditionSymbol(*conditional->conditions[0].expr))
            usage[resetSignal].syncLocation = conditional->conditions[0].expr->sourceRange.start();
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void finalize() {
        for (auto& [symbol, info] : usage) {
            if (info.asyncLocation && info.syncLocation) {
                diags.add(diag::LintW448ResetAndRegisterSemantics, *info.syncLocation);
                return;
            }
        }
    }
};

} // namespace lint_w448_reset_and_register_semantics

using namespace lint_w448_reset_and_register_semantics;

class LintW448ResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW448ResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW448ResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reset/set is used both synchronously and asynchronously";
    }
    std::string name() const override { return "LintW448ResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reset/set is used both synchronously and asynchronously";
    }
};

REGISTER(LintW448ResetAndRegisterSemantics, LintW448ResetAndRegisterSemantics, TidyKind::Synthesis)
