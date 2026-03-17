// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <set>

using namespace slang;
using namespace slang::ast;

namespace lint_w502_suspicious_sensitivity_list {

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

static std::set<std::string_view> collectSensitivityNames(const TimedStatement& timed) {
    std::set<std::string_view> result;

    auto addEventName = [&](const SignalEventControl& control) {
        if (auto* symbol = control.expr.getSymbolReference())
            result.emplace(symbol->name);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        addEventName(timed.timing.as<SignalEventControl>());
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent)
                addEventName(ev->as<SignalEventControl>());
        }
    }

    return result;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        auto sensitivityNames = collectSensitivityNames(timed);
        if (sensitivityNames.empty())
            return;

        bool writesSensitiveSignal = false;
        timed.stmt.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            if (auto* lhs = getBaseValueSymbol(expr.left())) {
                if (sensitivityNames.count(lhs->name))
                    writesSensitiveSignal = true;
            }
        }));

        if (writesSensitiveSignal)
            diags.add(diag::LintW502SuspiciousSensitivityList, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w502_suspicious_sensitivity_list

using namespace lint_w502_suspicious_sensitivity_list;

class LintW502SuspiciousSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW502SuspiciousSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW502SuspiciousSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a variable in the sensitivity list is not modified inside the always block";
    }
    std::string name() const override { return "LintW502SuspiciousSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a variable in the sensitivity list is not modified inside the always block";
    }
};

REGISTER(LintW502SuspiciousSensitivityList, LintW502SuspiciousSensitivityList, TidyKind::Synthesis)
