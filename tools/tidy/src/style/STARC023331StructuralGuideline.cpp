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

namespace starc023331_structural_guideline {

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        std::unordered_set<const ValueSymbol*> clocks;
        auto collectClock = [&](const SignalEventControl& control) {
            if (auto* clock = getBaseValueSymbol(control.expr))
                clocks.emplace(clock);
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            collectClock(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    collectClock(event->as<SignalEventControl>());
            }
        }

        bool foundClockOnData = false;
        SourceLocation location = symbol.location;
        timed.stmt.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            if (foundClockOnData)
                return;

            expr.right().visit(makeVisitor([&](auto&, const NamedValueExpression& valueExpr) {
                auto* value = valueExpr.getSymbolReference();
                auto* symbolRef = value ? value->as_if<ValueSymbol>() : nullptr;
                if (symbolRef && clocks.count(symbolRef)) {
                    foundClockOnData = true;
                    location = valueExpr.sourceRange.start();
                }
            }));
        }));

        if (foundClockOnData)
            diags.add(diag::STARC023331StructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc023331_structural_guideline

using namespace starc023331_structural_guideline;

class STARC023331StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023331StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023331StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use a clock signal as data in sequential logic";
    }
    std::string name() const override { return "STARC023331StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects clock signals used on data paths of flip-flops";
    }
};

REGISTER(STARC023331StructuralGuideline, STARC023331StructuralGuideline, TidyKind::Style)
