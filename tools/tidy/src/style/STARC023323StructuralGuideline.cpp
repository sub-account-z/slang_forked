// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/analysis/AnalysisManager.h"
#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc023323_structural_guideline {

static bool isClockName(std::string_view name) {
    return name.find("clk") != std::string_view::npos ||
           name.find("clock") != std::string_view::npos;
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (AssignmentExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<AssignmentExpression>().left());

    if (ConversionExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ConversionExpression>().operand());

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isClockLikeInstanceOutput(const ValueSymbol& symbol,
                                      const slang::analysis::AnalysisManager& analysisManager) {
    auto drivers = analysisManager.getDrivers(symbol);
    for (auto& [driver, _] : drivers) {
        if (!driver || !driver->flags.has(slang::analysis::DriverFlags::OutputPort))
            continue;

        auto* instance = driver->containingSymbol->as_if<InstanceSymbol>();
        if (!instance || !instance->isModule())
            continue;

        for (auto* connection : instance->getPortConnections()) {
            if (!connection || connection->port.kind != SymbolKind::Port)
                continue;

            auto& port = connection->port.as<PortSymbol>();
            if (port.direction != ArgumentDirection::Out || !isClockName(port.name))
                continue;

            auto* expr = connection->getExpression();
            if (!expr)
                continue;

            auto* value = getBaseValueSymbol(*expr);
            if (value == &symbol)
                return true;
        }
    }

    return false;
}

struct OutputCollector : ASTVisitor<OutputCollector, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> instanceOutputs;

    void handle(const InstanceSymbol& symbol) {
        if (!symbol.isModule())
            return;

        for (auto* connection : symbol.getPortConnections()) {
            if (!connection || connection->port.kind != SymbolKind::Port)
                continue;

            auto& port = connection->port.as<PortSymbol>();
            if (port.direction != ArgumentDirection::Out || !isClockName(port.name))
                continue;

            auto* expr = connection->getExpression();
            if (!expr)
                continue;

            auto* value = getBaseValueSymbol(*expr);
            if (value)
                instanceOutputs.emplace(value);
        }
    }
};

struct ClockUseVisitor : public TidyVisitor, ASTVisitor<ClockUseVisitor, true, true, false, true> {
    const slang::analysis::AnalysisManager& analysisManager;
    const std::unordered_set<const ValueSymbol*>& instanceOutputs;

    ClockUseVisitor(Diagnostics& diagnostics, const slang::analysis::AnalysisManager& analysisManager,
                    const std::unordered_set<const ValueSymbol*>& instanceOutputs) :
        TidyVisitor(diagnostics), analysisManager(analysisManager), instanceOutputs(instanceOutputs) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto checkClock = [&](const SignalEventControl& control) {
            auto* clock = getBaseValueSymbol(control.expr);
            if (clock && (instanceOutputs.count(clock) ||
                          isClockLikeInstanceOutput(*clock, analysisManager))) {
                diags.add(diag::STARC023323StructuralGuideline, control.expr.sourceRange.start());
            }
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            checkClock(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    checkClock(event->as<SignalEventControl>());
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc023323_structural_guideline

using namespace starc023323_structural_guideline;

class STARC023323StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023323StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root,
               const slang::analysis::AnalysisManager& analysisManager) override {
        OutputCollector collector;
        root.visit(collector);

        ClockUseVisitor visitor(diagnostics, analysisManager, collector.instanceOutputs);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023323StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Do not use black-box or instance-generated clock outputs to drive sequential logic"; }
    std::string name() const override { return "STARC023323StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Rejects sequential clocks sourced from instance outputs"; }
};

REGISTER(STARC023323StructuralGuideline, STARC023323StructuralGuideline, TidyKind::Style)
