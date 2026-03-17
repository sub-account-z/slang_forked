// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/BlockSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021316_structural_guideline {

static std::vector<std::string> collectAsyncResetSignals(const ProceduralBlockSymbol& symbol) {
    std::vector<std::string> names;
    if (symbol.getBody().kind != StatementKind::Timed)
        return names;

    auto& timed = symbol.getBody().as<TimedStatement>();
    auto addEvent = [&](const SignalEventControl& event) {
        if (event.edge == EdgeKind::None)
            return;
        if (auto* ref = event.expr.getSymbolReference())
            names.emplace_back(std::string(ref->name));
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent)
        addEvent(timed.timing.as<SignalEventControl>());
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* item : timed.timing.as<EventListControl>().events) {
            if (item->kind == TimingControlKind::SignalEvent)
                addEvent(item->as<SignalEventControl>());
        }
    }

    return names;
}

static bool referencesResetSignal(const Expression& expr,
                                  const std::vector<std::string>& resetSignals) {
    const Expression* current = &expr;
    while (current->kind == ExpressionKind::UnaryOp)
        current = &current->as<UnaryExpression>().operand();

    if (auto* ref = current->getSymbolReference())
        return std::find(resetSignals.begin(), resetSignals.end(), std::string(ref->name)) !=
               resetSignals.end();

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF || !symbol.getSyntax())
            return;

        auto resetSignals = collectAsyncResetSignals(symbol);
        if (resetSignals.empty())
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (timed.stmt.kind != StatementKind::Conditional)
            return;

        auto& conditional = timed.stmt.as<ConditionalStatement>();
        auto* elseStmt = conditional.ifFalse;
        if (!elseStmt || elseStmt->kind != StatementKind::Conditional)
            return;

        auto& elseIf = elseStmt->as<ConditionalStatement>();
        for (auto& condition : elseIf.conditions) {
            if (referencesResetSignal(*condition.expr, resetSignals)) {
                diags.add(diag::STARC021316StructuralGuideline, elseIf.sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021316_structural_guideline

using namespace starc021316_structural_guideline;

class STARC021316StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021316StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021316StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not re-check an asynchronous reset signal in an else-if branch";
    }
    std::string name() const override { return "STARC021316StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects else-if conditions that test the asynchronous reset again";
    }
};

REGISTER(STARC021316StructuralGuideline, STARC021316StructuralGuideline, TidyKind::Style)
