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

namespace lint_w456a_suspicious_sensitivity_list {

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

static bool hasEdgeSensitiveEvent(const TimedStatement& timed) {
    auto isEdgeEvent = [](const SignalEventControl& control) {
        return control.edge == EdgeKind::PosEdge || control.edge == EdgeKind::NegEdge;
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return isEdgeEvent(timed.timing.as<SignalEventControl>());

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent &&
                isEdgeEvent(ev->as<SignalEventControl>())) {
                return true;
            }
        }
    }

    return false;
}

struct BodyInfoVisitor : ASTVisitor<BodyInfoVisitor, true, true, false, true> {
    std::set<std::string_view> readNames;
    std::set<std::string_view> writtenNames;

    void handle(const NamedValueExpression& expr) {
        if (auto* symbol = expr.getSymbolReference())
            readNames.emplace(symbol->name);
    }

    void handle(const AssignmentExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr.left()))
            writtenNames.emplace(symbol->name);
        visitDefault(expr);
    }
};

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
        if (hasEdgeSensitiveEvent(timed))
            return;

        auto sensitivityNames = collectSensitivityNames(timed);
        if (sensitivityNames.empty())
            return;

        BodyInfoVisitor bodyInfo;
        timed.stmt.visit(bodyInfo);

        for (auto name : sensitivityNames) {
            if (!bodyInfo.readNames.count(name)) {
                diags.add(diag::LintW456aSuspiciousSensitivityList, symbol.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w456a_suspicious_sensitivity_list

using namespace lint_w456a_suspicious_sensitivity_list;

class LintW456aSuspiciousSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW456aSuspiciousSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW456aSuspiciousSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A signal is included in the sensitivity list of a combinational always block but none of its bits are read in that block";
    }
    std::string name() const override { return "LintW456aSuspiciousSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A signal is included in the sensitivity list of a combinational always block but none of its bits are read in that block";
    }
};

REGISTER(LintW456aSuspiciousSensitivityList, LintW456aSuspiciousSensitivityList, TidyKind::Synthesis)
