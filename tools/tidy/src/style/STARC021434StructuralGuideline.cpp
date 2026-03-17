// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc021434_structural_guideline {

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

static void collectClockSignals(const TimingControl& timing,
                                std::unordered_set<const ValueSymbol*>& clockSignals) {
    auto addSignal = [&](const SignalEventControl& control) {
        // Async reset edges should not be treated as clocks for this rule.
        if (control.edge != EdgeKind::PosEdge)
            return;
        if (auto* signal = getBaseValueSymbol(control.expr))
            clockSignals.emplace(signal);
    };

    if (timing.kind == TimingControlKind::SignalEvent) {
        addSignal(timing.as<SignalEventControl>());
    }
    else if (timing.kind == TimingControlKind::EventList) {
        for (auto* event : timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent)
                addSignal(event->as<SignalEventControl>());
        }
    }
}

static bool expressionUsesClockSignal(const Expression& expr,
                                      const std::unordered_set<const ValueSymbol*>& clockSignals) {
    bool found = false;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& named) {
        if (auto* signal = getBaseValueSymbol(named); signal && clockSignals.count(signal))
            found = true;
    }));
    return found;
}

static void reportClockAsData(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC021434StructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> clockSignals;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        collectClockSignals(body.as<TimedStatement>().timing, clockSignals);
    }

    void handle(const AssignmentExpression& expr) {
        if (expressionUsesClockSignal(expr.right(), clockSignals))
            reportClockAsData(diags, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021434_structural_guideline

using namespace starc021434_structural_guideline;

class STARC021434StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021434StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021434StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use a clock signal as ordinary data or combinational logic";
    }
    std::string name() const override { return "STARC021434StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use a clock signal as ordinary data or combinational logic";
    }
};

REGISTER(STARC021434StructuralGuideline, STARC021434StructuralGuideline, TidyKind::Style)
