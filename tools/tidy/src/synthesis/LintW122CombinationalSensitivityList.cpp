// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/CallExpression.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

#include <set>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w122_combinational_sensitivity_list {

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

static void collectAssignedSymbols(const Statement& stmt,
                                   std::unordered_set<const ValueSymbol*>& assigned) {
    stmt.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr.left()))
            assigned.emplace(symbol);
    }));
}

static bool infersLatch(const Statement& stmt) {
    std::unordered_set<const ValueSymbol*> defaultAssigned;
    auto checkStatement = [&](const Statement& current) {
        if (auto* conditional = current.as_if<ConditionalStatement>()) {
            if (!conditional->ifFalse) {
                std::unordered_set<const ValueSymbol*> assigned;
                collectAssignedSymbols(conditional->ifTrue, assigned);
                for (auto* symbolRef : assigned) {
                    if (!defaultAssigned.count(symbolRef))
                        return true;
                }
            }
        }
        else if (auto* caseStmt = current.as_if<CaseStatement>()) {
            if (!caseStmt->defaultCase)
                return true;
        }

        collectAssignedSymbols(current, defaultAssigned);
        return false;
    };

    if (stmt.kind == StatementKind::Timed)
        return checkStatement(stmt.as<TimedStatement>().stmt);

    if (stmt.kind == StatementKind::Block && stmt.as<BlockStatement>().body.kind != StatementKind::List)
        return infersLatch(stmt.as<BlockStatement>().body);

    if (stmt.kind == StatementKind::Block && stmt.as<BlockStatement>().body.kind == StatementKind::List) {
        for (auto* item : stmt.as<BlockStatement>().body.as<StatementList>().list) {
            if (item && checkStatement(*item))
                return true;
        }
        return false;
    }

    return checkStatement(stmt);
}

struct BodyInfoVisitor : ASTVisitor<BodyInfoVisitor, true, true, false, true> {
    std::set<std::string_view> readNames;
    std::set<std::string_view> lhsNames;
    bool hasCall = false;

    void handle(const AssignmentExpression& expr) {
        CollectIdentifiers lhsVisitor;
        expr.left().visit(lhsVisitor);
        lhsNames.insert(lhsVisitor.identifiers.begin(), lhsVisitor.identifiers.end());
        visitDefault(expr);
    }

    void handle(const NamedValueExpression& expr) {
        if (auto* symbol = expr.getSymbolReference())
            readNames.emplace(symbol->name);
    }

    void handle(const CallExpression& expr) {
        hasCall = true;
        visitDefault(expr);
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
        if (hasEdgeSensitiveEvent(timed) || infersLatch(timed.stmt))
            return;

        auto sensitivityNames = collectSensitivityNames(timed);

        BodyInfoVisitor bodyInfo;
        timed.stmt.visit(bodyInfo);

        if (sensitivityNames.empty() && bodyInfo.hasCall) {
            diags.add(diag::LintW122CombinationalSensitivityList, symbol.location);
            return;
        }

        for (auto name : bodyInfo.readNames) {
            if (bodyInfo.lhsNames.count(name))
                continue;
            if (!sensitivityNames.count(name)) {
                diags.add(diag::LintW122CombinationalSensitivityList, symbol.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w122_combinational_sensitivity_list

using namespace lint_w122_combinational_sensitivity_list;

class LintW122CombinationalSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW122CombinationalSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW122CombinationalSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A signal is read inside a combinational always block but is not included in the sensitivity list";
    }
    std::string name() const override { return "LintW122CombinationalSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A signal is read inside a combinational always block but is not included in the sensitivity list";
    }
};

REGISTER(LintW122CombinationalSensitivityList, LintW122CombinationalSensitivityList,
         TidyKind::Synthesis)
