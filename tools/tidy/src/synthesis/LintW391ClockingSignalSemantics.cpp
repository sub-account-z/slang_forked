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
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/ValueSymbol.h"

#include <set>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w391_clocking_signal_semantics {

struct ClockEdgeUsage {
    bool posedge = false;
    bool negedge = false;
    SourceLocation location;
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

static const ValueSymbol* getConditionSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* unary = unwrapped.as_if<UnaryExpression>())
        return getBaseValueSymbol(unary->operand());
    return getBaseValueSymbol(unwrapped);
}

static std::set<const ValueSymbol*> collectAsyncSignals(const Statement& stmt) {
    std::set<const ValueSymbol*> result;
    auto* conditional = getTopConditional(stmt);
    const ConditionalStatement* current = conditional;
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

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto definitionKind = symbol.getDefinition().definitionKind;
        if (definitionKind != DefinitionKind::Module && definitionKind != DefinitionKind::Interface)
            return;

        std::unordered_map<const ValueSymbol*, ClockEdgeUsage> clockUsage;

        for (auto& block : symbol.membersOfType<ProceduralBlockSymbol>()) {
            if (block.procedureKind != ProceduralBlockKind::Always &&
                block.procedureKind != ProceduralBlockKind::AlwaysFF) {
                continue;
            }

            auto& body = block.getBody();
            if (body.kind != StatementKind::Timed)
                continue;

            auto& timed = body.as<TimedStatement>();
            auto asyncSignals = collectAsyncSignals(timed.stmt);
            auto addEvent = [&](const SignalEventControl& control) {
                auto* signal = getBaseValueSymbol(control.expr);
                if (!signal)
                    return;
                if (control.edge != EdgeKind::PosEdge && control.edge != EdgeKind::NegEdge)
                    return;
                if (asyncSignals.contains(signal))
                    return;

                auto& usage = clockUsage[signal];
                if (!usage.location)
                    usage.location = block.location;

                if (control.edge == EdgeKind::PosEdge)
                    usage.posedge = true;
                else
                    usage.negedge = true;
            };

            if (timed.timing.kind == TimingControlKind::SignalEvent) {
                addEvent(timed.timing.as<SignalEventControl>());
            }
            else if (timed.timing.kind == TimingControlKind::EventList) {
                for (auto* event : timed.timing.as<EventListControl>().events) {
                    if (event->kind == TimingControlKind::SignalEvent)
                        addEvent(event->as<SignalEventControl>());
                }
            }
        }

        for (const auto& [signal, usage] : clockUsage) {
            if (usage.posedge && usage.negedge) {
                diags.add(diag::LintW391ClockingSignalSemantics, usage.location);
                return;
            }
        }
    }
};

} // namespace lint_w391_clocking_signal_semantics

using namespace lint_w391_clocking_signal_semantics;

class LintW391ClockingSignalSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW391ClockingSignalSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW391ClockingSignalSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Design has a clock driving it on both edges";
    }
    std::string name() const override { return "LintW391ClockingSignalSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Design has a clock driving it on both edges";
    }
};

REGISTER(LintW391ClockingSignalSemantics, LintW391ClockingSignalSemantics, TidyKind::Synthesis)
