// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace starc022516_structural_guideline {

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

static bool isInoutPortBacked(const ValueSymbol& symbol) {
    for (auto* backref = symbol.getFirstPortBackref(); backref;
         backref = backref->getNextBackreference()) {
        if (backref->port->direction == ArgumentDirection::InOut)
            return true;
    }

    return false;
}

static bool containsHighImpedance(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], logic_t::z))
            return true;
    }

    return false;
}

static bool containsZLiteral(const Expression& expr) {
    struct ZLiteralFinder : ASTVisitor<ZLiteralFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) { found = containsHighImpedance(lit.getValue()); }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = exactlyEqual(lit.getLiteralValue(), logic_t::z);
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* lhs = getBaseValueSymbol(assignment->left());
        auto* rhs = getBaseValueSymbol(assignment->right());

        if (rhs && isInoutPortBacked(*rhs)) {
            diags.add(diag::STARC022516StructuralGuideline, assignment->right().sourceRange.start());
            return;
        }

        if (lhs && isInoutPortBacked(*lhs) && !containsZLiteral(assignment->right()))
            diags.add(diag::STARC022516StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc022516_structural_guideline

using namespace starc022516_structural_guideline;

class STARC022516StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022516StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022516StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not connect inout ports directly without explicit tristate control";
    }
    std::string name() const override { return "STARC022516StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects direct assignments to or from inout ports";
    }
};

REGISTER(STARC022516StructuralGuideline, STARC022516StructuralGuideline, TidyKind::Style)
