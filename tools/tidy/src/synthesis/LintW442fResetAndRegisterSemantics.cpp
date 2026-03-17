// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

#include <optional>

using namespace slang;
using namespace slang::ast;

namespace lint_w442f_reset_and_register_semantics {

static bool isResetLikeName(std::string_view name) {
    return name.find("reset") != std::string_view::npos || name.find("rst") != std::string_view::npos ||
           name.find("set") != std::string_view::npos;
}

static bool isResetConditionExpr(const Expression& expr) {
    bool found = false;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& valueExpr) {
        if (isResetLikeName(valueExpr.symbol.name))
            found = true;
    }));
    return found;
}

static bool hasIllegalResetOperator(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    auto* binary = unwrapped.as_if<BinaryExpression>();
    if (!binary)
        return false;

    switch (binary->op) {
        case BinaryOperator::Equality:
        case BinaryOperator::Inequality:
        case BinaryOperator::CaseEquality:
        case BinaryOperator::CaseInequality:
        case BinaryOperator::WildcardEquality:
        case BinaryOperator::WildcardInequality:
            return false;
        default:
            return isResetConditionExpr(unwrapped);
    }
}

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    const Statement* current = &stmt;
    while (true) {
        if (current->kind == StatementKind::Block) {
            current = &current->as<BlockStatement>().body;
            continue;
        }

        if (current->kind == StatementKind::List) {
            auto& list = current->as<StatementList>();
            if (list.list.empty() || !list.list[0])
                return nullptr;
            current = list.list[0];
            continue;
        }

        break;
    }

    return current->as_if<ConditionalStatement>();
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF) {
            return;
        }

        auto* timed = symbol.getBody().as_if<TimedStatement>();
        if (!timed)
            return;

        bool hasEdgeEvent = false;
        auto markEdge = [&](const SignalEventControl& control) {
            if (control.edge == EdgeKind::PosEdge || control.edge == EdgeKind::NegEdge)
                hasEdgeEvent = true;
        };

        if (timed->timing.kind == TimingControlKind::SignalEvent)
            markEdge(timed->timing.as<SignalEventControl>());
        else if (timed->timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed->timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    markEdge(event->as<SignalEventControl>());
            }
        }

        if (!hasEdgeEvent)
            return;

        auto* conditional = getTopConditional(timed->stmt);
        if (!conditional)
            return;

        for (auto& condition : conditional->conditions) {
            if (!condition.expr || !isResetConditionExpr(*condition.expr))
                continue;

            if (hasIllegalResetOperator(*condition.expr)) {
                diags.add(diag::LintW442fResetAndRegisterSemantics, condition.expr->sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w442f_reset_and_register_semantics

using namespace lint_w442f_reset_and_register_semantics;

class LintW442fResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW442fResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW442fResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Only '==' and '!=' binary operators are allowed in validation of the asynchronous reset/set condition";
    }
    std::string name() const override { return "LintW442fResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Only '==' and '!=' binary operators are allowed in validation of the asynchronous reset/set condition";
    }
};

REGISTER(LintW442fResetAndRegisterSemantics, LintW442fResetAndRegisterSemantics, TidyKind::Synthesis)
