// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace chk_sensitivity_expression_par {

static void reportParenthesizedSensitivity(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ChkSensitivityExpressionPar, location);
}

static bool hasParenthesizedEdgeExpression(const TimedStatement& timed) {
    auto hasParenForEvent = [&](const SignalEventControl& control) {
        return control.expr.syntax &&
               control.expr.syntax->kind == syntax::SyntaxKind::ParenthesizedExpression;
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return hasParenForEvent(timed.timing.as<SignalEventControl>());

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                hasParenForEvent(event->as<SignalEventControl>())) {
                return true;
            }
        }
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        if (hasParenthesizedEdgeExpression(body.as<TimedStatement>()))
            reportParenthesizedSensitivity(diags, symbol.location);
    }
};

} // namespace chk_sensitivity_expression_par

using namespace chk_sensitivity_expression_par;

class ChkSensitivityExpressionPar : public TidyCheck {
public:
    [[maybe_unused]] explicit ChkSensitivityExpressionPar(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ChkSensitivityExpressionPar; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Expression uses parenthesis '()' in the sensitivity list"; }
    std::string name() const override { return "ChkSensitivityExpressionPar"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Expression uses parenthesis '()' in the sensitivity list"; }
};

REGISTER(ChkSensitivityExpressionPar, ChkSensitivityExpressionPar, TidyKind::Synthesis)
