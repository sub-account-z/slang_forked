// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc021211a_structural_guideline {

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> posedgeSignals;
    std::unordered_set<const ValueSymbol*> negedgeSignals;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto addEvent = [&](const SignalEventControl& event) {
            if (event.edge != EdgeKind::PosEdge && event.edge != EdgeKind::NegEdge)
                return;

            auto* value = getBaseValueSymbol(event.expr);
            if (!value)
                return;

            if (event.edge == EdgeKind::PosEdge) {
                if (negedgeSignals.count(value))
                    diags.add(diag::STARC021211aStructuralGuideline, event.expr.sourceRange.start());
                posedgeSignals.emplace(value);
            }
            else {
                if (posedgeSignals.count(value))
                    diags.add(diag::STARC021211aStructuralGuideline, event.expr.sourceRange.start());
                negedgeSignals.emplace(value);
            }
        };

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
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

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021211a_structural_guideline

using namespace starc021211a_structural_guideline;

class STARC021211aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021211aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021211aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not trigger the same clock on both rising and falling edges in separate sequential blocks";
    }
    std::string name() const override { return "STARC021211aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects mixed posedge and negedge use of the same clock signal";
    }
};

REGISTER(STARC021211aStructuralGuideline, STARC021211aStructuralGuideline, TidyKind::Style)
