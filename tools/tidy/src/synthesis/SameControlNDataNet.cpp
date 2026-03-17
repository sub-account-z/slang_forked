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

using namespace slang;
using namespace slang::ast;

namespace same_control_n_data_net {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

static SmallVector<const ValueSymbol*> collectEdgeSensitiveSignals(const TimedStatement& timed) {
    SmallVector<const ValueSymbol*> signals;

    auto addSignal = [&](const SignalEventControl& control) {
        if (control.edge == EdgeKind::None)
            return;

        if (auto* signal = getBaseValueSymbol(control.expr))
            signals.push_back(signal);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        addSignal(timed.timing.as<SignalEventControl>());
        return signals;
    }

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent)
                addSignal(event->as<SignalEventControl>());
        }
    }

    return signals;
}

static bool isResetLikeName(std::string_view name) {
    return name.find("rst") != std::string_view::npos ||
           name.find("reset") != std::string_view::npos ||
           name.find("arst") != std::string_view::npos ||
           name.find("srst") != std::string_view::npos ||
           name.find("set") != std::string_view::npos;
}

static bool getControlConditionSymbol(const Expression& expr, const ValueSymbol*& symbol) {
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

static bool hasMismatchedControlAndDataUsage(const ProceduralBlockSymbol& symbol) {
    if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
        return false;

    auto& body = symbol.getBody();
    if (body.kind != StatementKind::Timed)
        return false;

    auto& timed = body.as<TimedStatement>();
    auto edgeSignals = collectEdgeSensitiveSignals(timed);
    auto* conditional = getTopConditional(timed.stmt);

    if (edgeSignals.size() >= 2) {
        if (!conditional || conditional->conditions.empty() || !conditional->conditions[0].expr)
            return true;

        const ValueSymbol* controlSignal = nullptr;
        if (!getControlConditionSymbol(*conditional->conditions[0].expr, controlSignal))
            return true;

        bool matchedEventSignal = false;
        for (size_t index = 1; index < edgeSignals.size(); index++) {
            if (edgeSignals[index] == controlSignal) {
                matchedEventSignal = true;
                break;
            }
        }

        return !matchedEventSignal || !conditional->ifFalse;
    }

    if (!conditional || conditional->conditions.empty() || !conditional->conditions[0].expr)
        return false;

    const ValueSymbol* controlSignal = nullptr;
    if (!getControlConditionSymbol(*conditional->conditions[0].expr, controlSignal))
        return false;

    return controlSignal && isResetLikeName(controlSignal->name);
}

static void reportControlDataMismatch(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::SameControlNDataNet, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (hasMismatchedControlAndDataUsage(symbol))
            reportControlDataMismatch(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace same_control_n_data_net

using namespace same_control_n_data_net;

class SameControlNDataNet : public TidyCheck {
public:
    [[maybe_unused]] explicit SameControlNDataNet(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SameControlNDataNet; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Control (set/reset) signal used as data for the same flip-flop";
    }
    std::string name() const override { return "SameControlNDataNet"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Control (set/reset) signal used as data for the same flip-flop";
    }
};

REGISTER(SameControlNDataNet, SameControlNDataNet, TidyKind::Synthesis)
