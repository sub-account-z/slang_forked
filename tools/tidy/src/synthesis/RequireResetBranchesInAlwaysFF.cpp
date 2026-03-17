// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"

using namespace slang;
using namespace slang::ast;

namespace require_reset_branches_in_always_ff {

static bool isResetLikeName(std::string_view name) {
    std::string lowered(name);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return char(std::tolower(ch));
    });
    return lowered.find("rst") != std::string::npos || lowered.find("reset") != std::string::npos;
}

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    const Statement* current = &stmt;
    while (true) {
        if (current->kind == StatementKind::Timed) {
            current = &current->as<TimedStatement>().stmt;
            continue;
        }

        if (current->kind == StatementKind::Block) {
            current = &current->as<BlockStatement>().body;
            continue;
        }

        if (current->kind == StatementKind::List) {
            auto& list = current->as<StatementList>().list;
            if (list.empty() || !list[0])
                return nullptr;
            current = list[0];
            continue;
        }

        break;
    }

    return current->as_if<ConditionalStatement>();
}

static bool expressionUsesResetLikeSignal(const Expression& expr) {
    bool found = false;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& value) {
        if (isResetLikeName(value.symbol.name))
            found = true;
    }));
    return found;
}

static bool hasResetSensitivity(const ProceduralBlockSymbol& symbol) {
    auto* timed = symbol.getBody().as_if<TimedStatement>();
    if (!timed)
        return false;

    auto noteEvent = [](const SignalEventControl& control) {
        auto* ref = control.expr.getSymbolReference();
        return ref && isResetLikeName(ref->name);
    };

    if (timed->timing.kind == TimingControlKind::SignalEvent)
        return noteEvent(timed->timing.as<SignalEventControl>());

    if (timed->timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed->timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent && noteEvent(event->as<SignalEventControl>()))
                return true;
        }
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        bool resetSensitivity = hasResetSensitivity(symbol);
        auto* conditional = getTopConditional(symbol.getBody());

        if (resetSensitivity) {
            if (!conditional) {
                diags.add(diag::RequireResetBranchesInAlwaysFF, symbol.location);
                return;
            }

            bool resetInCondition = false;
            for (auto& condition : conditional->conditions) {
                if (condition.expr && expressionUsesResetLikeSignal(*condition.expr)) {
                    resetInCondition = true;
                    break;
                }
            }

            if (!resetInCondition || !conditional->ifFalse) {
                diags.add(diag::RequireResetBranchesInAlwaysFF, conditional->sourceRange.start());
                return;
            }
        }
        else if (conditional) {
            for (auto& condition : conditional->conditions) {
                if (condition.expr && expressionUsesResetLikeSignal(*condition.expr)) {
                    diags.add(diag::RequireResetBranchesInAlwaysFF, condition.expr->sourceRange.start());
                    return;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace require_reset_branches_in_always_ff

using namespace require_reset_branches_in_always_ff;

class RequireResetBranchesInAlwaysFF : public TidyCheck {
public:
    [[maybe_unused]] explicit RequireResetBranchesInAlwaysFF(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::RequireResetBranchesInAlwaysFF; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Require reset-sensitive always_ff blocks to include both reset and non-reset branches";
    }
    std::string name() const override { return "RequireResetBranchesInAlwaysFF"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Require reset-sensitive always_ff blocks to include both reset and non-reset branches";
    }
};

REGISTER(RequireResetBranchesInAlwaysFF, RequireResetBranchesInAlwaysFF, TidyKind::Synthesis)
