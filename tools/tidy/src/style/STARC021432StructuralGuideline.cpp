// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_set>

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/BlockSymbols.h"
#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021432_structural_guideline {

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

struct PendingClockCheck {
    const ValueSymbol* signal;
    SourceLocation location;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_set<const ValueSymbol*> flopOutputs;
    std::vector<PendingClockCheck> pendingClockChecks;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto addClock = [&](const SignalEventControl& event) {
            if (event.edge == EdgeKind::None)
                return;
            auto* ref = event.expr.getSymbolReference();
            auto* value = ref ? ref->as_if<ValueSymbol>() : nullptr;
            if (value)
                pendingClockChecks.push_back({value, event.expr.sourceRange.start()});
        };

        if (timed.timing.kind == TimingControlKind::SignalEvent)
            addClock(timed.timing.as<SignalEventControl>());
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* item : timed.timing.as<EventListControl>().events) {
                if (item->kind == TimingControlKind::SignalEvent)
                    addClock(item->as<SignalEventControl>());
            }
        }

        symbol.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            if (auto* lhs = getBaseValueSymbol(expr.left()))
                flopOutputs.emplace(lhs);
        }));
    }

    void finalize() {
        std::unordered_set<SourceLocation> diagged;
        for (auto& check : pendingClockChecks) {
            if (flopOutputs.contains(check.signal) && diagged.emplace(check.location).second)
                diags.add(diag::STARC021432StructuralGuideline, check.location);
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021432_structural_guideline

using namespace starc021432_structural_guideline;

class STARC021432StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021432StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021432StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use the output of one flip-flop as the clock of another";
    }
    std::string name() const override { return "STARC021432StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects flip-flop outputs reused as clocks";
    }
};

REGISTER(STARC021432StructuralGuideline, STARC021432StructuralGuideline, TidyKind::Style)
