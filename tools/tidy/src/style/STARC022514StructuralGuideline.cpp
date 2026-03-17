// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/ast/types/NetType.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022514_structural_guideline {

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

static bool isTriNet(const ValueSymbol& value) {
    auto* net = value.as_if<NetSymbol>();
    if (!net)
        return false;

    switch (net->netType.netKind) {
        case NetType::Tri:
        case NetType::Tri0:
        case NetType::Tri1:
        case NetType::TriReg:
        case NetType::TriAnd:
        case NetType::TriOr:
            return true;
        default:
            return false;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_map<const ValueSymbol*, uint32_t> triDriverCounts;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* value = getBaseValueSymbol(assignment->left());
        if (!value || !isTriNet(*value))
            return;

        auto& count = triDriverCounts[value];
        count++;
        if (count > 2)
            diags.add(diag::STARC022514StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022514_structural_guideline

using namespace starc022514_structural_guideline;

class STARC022514StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022514StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022514StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Limit tristate buses to at most two active drivers";
    }
    std::string name() const override { return "STARC022514StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects tristate nets driven by more than two sources";
    }
};

REGISTER(STARC022514StructuralGuideline, STARC022514StructuralGuideline, TidyKind::Style)
