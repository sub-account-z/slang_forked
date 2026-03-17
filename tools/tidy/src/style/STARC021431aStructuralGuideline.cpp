// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021431a_structural_guideline {

static bool isGatedClockExpr(const Expression& expr) {
    if (BinaryExpression::isKind(expr.kind)) {
        auto op = expr.as<BinaryExpression>().op;
        return op == BinaryOperator::BinaryAnd || op == BinaryOperator::BinaryOr ||
               op == BinaryOperator::BinaryXor;
    }

    if (NamedValueExpression::isKind(expr.kind)) {
        auto* symbol = expr.as<NamedValueExpression>().getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (value && value->getInitializer())
            return isGatedClockExpr(*value->getInitializer());
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto checkSignal = [&](const SignalEventControl& control) {
            if (control.edge != EdgeKind::None && isGatedClockExpr(control.expr))
                diags.add(diag::STARC021431aStructuralGuideline, symbol.location);
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            checkSignal(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events) {
                if (ev->kind == TimingControlKind::SignalEvent)
                    checkSignal(ev->as<SignalEventControl>());
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc021431a_structural_guideline

using namespace starc021431a_structural_guideline;

class STARC021431aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021431aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021431aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "do not use gated clocks in sequential logic";
    }
    std::string name() const override { return "STARC021431aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Avoids gated clocks in sequential logic";
    }
};

REGISTER(STARC021431aStructuralGuideline, STARC021431aStructuralGuideline, TidyKind::Style)
