// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"

#include <set>

using namespace slang;
using namespace slang::ast;

namespace not_in_sensitivity {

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

static bool hasEdgeSensitiveEvent(const TimedStatement& timed) {
    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return timed.timing.as<SignalEventControl>().edge != EdgeKind::None;

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* ev : timed.timing.as<EventListControl>().events) {
            if (ev->kind == TimingControlKind::SignalEvent &&
                ev->as<SignalEventControl>().edge != EdgeKind::None) {
                return true;
            }
        }
    }

    return false;
}

static std::set<std::string_view> collectSensitivityNames(const TimedStatement& timed) {
    std::set<std::string_view> result;

    auto addEventName = [&](const SignalEventControl& control) {
        if (auto* symbol = getBaseValueSymbol(control.expr))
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

struct BodyInfoVisitor : ASTVisitor<BodyInfoVisitor, true, true, false, true> {
    std::set<std::string_view> readNames;
    std::set<std::string_view> lhsNames;

    void handle(const AssignmentExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr.left()))
            lhsNames.emplace(symbol->name);
        visitDefault(expr);
    }

    void handle(const NamedValueExpression& expr) {
        if (auto* symbol = expr.getSymbolReference())
            readNames.emplace(symbol->name);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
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

        for (auto name : bodyInfo.readNames) {
            if (bodyInfo.lhsNames.count(name))
                continue;
            if (!sensitivityNames.count(name)) {
                diags.add(diag::NotInSensitivity, symbol.location);
                return;
            }
        }
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace not_in_sensitivity

using namespace not_in_sensitivity;

class NotInSensitivity : public TidyCheck {
public:
    [[maybe_unused]] explicit NotInSensitivity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NotInSensitivity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "A signal is read inside a combinational always block but is not included in the sensitivity list ..."; }
    std::string name() const override { return "NotInSensitivity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "A signal is read inside a combinational always block but is not included in the sensitivity list ..."; }
};

REGISTER(NotInSensitivity, NotInSensitivity, TidyKind::Synthesis)
