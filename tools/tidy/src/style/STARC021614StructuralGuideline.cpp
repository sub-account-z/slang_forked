// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>
#include <utility>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace starc021614_structural_guideline {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool isClockLikeName(std::string_view name) {
    return name.find("clk") != std::string_view::npos ||
           name.find("clock") != std::string_view::npos;
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (!hasUsableType(expr))
        return nullptr;

    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool expressionUsesClockSource(const Expression& expr,
                                      const std::unordered_set<const ValueSymbol*>& generatedClocks) {
    bool found = false;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& named) {
        auto* symbol = getBaseValueSymbol(named);
        if (symbol && (generatedClocks.count(symbol) || isClockLikeName(symbol->name)))
            found = true;
    }));
    return found;
}

struct GeneratedClockCollector : public TidyVisitor,
                                ASTVisitor<GeneratedClockCollector, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> generatedClocks;
    std::vector<std::pair<const ValueSymbol*, const Expression*>> candidateAssignments;

    explicit GeneratedClockCollector(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assign = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assign)
            return;

        auto* lhs = getBaseValueSymbol(assign->left());
        if (!lhs)
            return;

        candidateAssignments.emplace_back(lhs, &assign->right());
    }

    void finalize() {
        bool changed = true;
        while (changed) {
            changed = false;
            for (auto& [lhs, rhs] : candidateAssignments) {
                if (!generatedClocks.count(lhs) && expressionUsesClockSource(*rhs, generatedClocks)) {
                    generatedClocks.emplace(lhs);
                    changed = true;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    const std::unordered_set<const ValueSymbol*>& generatedClocks;

    explicit MainVisitor(Diagnostics& diagnostics,
                         const std::unordered_set<const ValueSymbol*>& generatedClocks) :
        TidyVisitor(diagnostics), generatedClocks(generatedClocks) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto checkEvent = [&](const SignalEventControl& event) {
            if (event.edge == EdgeKind::None)
                return;

            auto* value = getBaseValueSymbol(event.expr);
            if (value && generatedClocks.count(value))
                diags.add(diag::STARC021614StructuralGuideline, event.expr.sourceRange.start());
        };

        auto& timed = symbol.getBody().as<TimedStatement>();
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            checkEvent(timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent)
                    checkEvent(event->as<SignalEventControl>());
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021614_structural_guideline

using namespace starc021614_structural_guideline;

class STARC021614StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021614StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        GeneratedClockCollector collector(diagnostics);
        root.visit(collector);
        collector.finalize();

        MainVisitor visitor(diagnostics, collector.generatedClocks);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021614StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use internally generated clocks as sequential clock inputs";
    }
    std::string name() const override { return "STARC021614StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects generated clocks used to trigger sequential logic";
    }
};

REGISTER(STARC021614StructuralGuideline, STARC021614StructuralGuideline, TidyKind::Style)
