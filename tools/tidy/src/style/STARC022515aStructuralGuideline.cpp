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

namespace starc022515a_structural_guideline {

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_map<const ValueSymbol*, uint32_t> driverCounts;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* value = getBaseValueSymbol(assignment->left());
        if (!value || isTriNet(*value))
            return;

        auto& count = driverCounts[value];
        count++;
        if (count > 1)
            diags.add(diag::STARC022515aStructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022515a_structural_guideline

using namespace starc022515a_structural_guideline;

class STARC022515aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022515aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022515aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not connect multiple continuous drivers to non-tristate nets";
    }
    std::string name() const override { return "STARC022515aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects multiple drivers on nets that are not declared as tri-state";
    }
};

REGISTER(STARC022515aStructuralGuideline, STARC022515aStructuralGuideline, TidyKind::Style)
