// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace starc021621_structural_guideline {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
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

static bool isOutputPortBacked(const ValueSymbol& symbol) {
    for (auto* backref = symbol.getFirstPortBackref(); backref;
         backref = backref->getNextBackreference()) {
        if (backref->port->direction == ArgumentDirection::Out)
            return true;
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* lhs = getBaseValueSymbol(assignment->left());
        if (lhs && isOutputPortBacked(*lhs))
            diags.add(diag::STARC021621StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021621_structural_guideline

using namespace starc021621_structural_guideline;

class STARC021621StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021621StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021621StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Avoid driving module outputs directly with continuous assignments";
    }
    std::string name() const override { return "STARC021621StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Avoids continuous assignments that directly drive output ports";
    }
};

REGISTER(STARC021621StructuralGuideline, STARC021621StructuralGuideline, TidyKind::Style)
