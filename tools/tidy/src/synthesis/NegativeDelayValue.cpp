// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace negative_delay_value {

static bool isNegativeConstant(const Expression& expr) {
    if (!UnaryExpression::isKind(expr.kind))
        return false;

    const auto& unary = expr.as<UnaryExpression>();
    if (unary.op != UnaryOperator::Minus)
        return false;

    return IntegerLiteral::isKind(unary.operand().kind);
}

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void reportIfNegative(const Expression& expr, SourceLocation fallback) {
        if (!isNegativeConstant(expr))
            return;

        auto location = getExpressionSourceLocation(expr).value_or(fallback);
        diags.add(diag::NegativeDelayValue, location);
    }

    void handle(const DelayControl& control) {
        reportIfNegative(control.expr, control.sourceRange.start());
    }

    void handle(const Delay3Control& control) {
        reportIfNegative(control.expr1, control.sourceRange.start());
        if (control.expr2)
            reportIfNegative(*control.expr2, control.sourceRange.start());
        if (control.expr3)
            reportIfNegative(*control.expr3, control.sourceRange.start());
    }

    void checkTimingControl(const TimingControl* tc) {
        if (!tc)
            return;
        if (tc->kind == TimingControlKind::Delay)
            handle(tc->as<DelayControl>());
        else if (tc->kind == TimingControlKind::Delay3)
            handle(tc->as<Delay3Control>());
    }

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        checkTimingControl(symbol.getDelay());
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        checkTimingControl(symbol.getDelay());
    }
};

} // namespace negative_delay_value

using namespace negative_delay_value;

class NegativeDelayValue final : public TidyCheck {
public:
    explicit NegativeDelayValue(TidyKind kind,
                                std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NegativeDelayValue; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override { return "delay values must not be negative"; }

    std::string name() const override { return "NegativeDelayValue"; }

    std::string description() const override {
        return R"(Reject negative delay values.

Examples:
1. violation: assign #(-1) y = a;
2. violation: wire #(-2) delayed;
3. violation: and #(-3) g1(y, a, b);
4. pass: assign #(1) y = a;
5. pass: and #(2) g1(y, a, b);)";
    }

    std::string shortDescription() const override {
        return "Rejects negative delay values";
    }
};

REGISTER(NegativeDelayValue, NegativeDelayValue, TidyKind::Synthesis)