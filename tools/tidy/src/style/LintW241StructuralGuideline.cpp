// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w241_structural_guideline {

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

struct AssignmentVisitor : ASTVisitor<AssignmentVisitor, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> assignedSymbols;

    void handle(const AssignmentExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr.left()))
            assignedSymbols.emplace(symbol);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        AssignmentVisitor assignmentVisitor;
        symbol.visit(assignmentVisitor);

        for (auto* member : symbol.getPortList()) {
            if (!member || member->kind != SymbolKind::Port)
                continue;

            auto& port = member->as<PortSymbol>();
            if (port.direction != ArgumentDirection::Out || !port.internalSymbol)
                continue;

            auto* value = port.internalSymbol->as_if<ValueSymbol>();
            if (!value || assignmentVisitor.assignedSymbols.contains(value))
                continue;

            diags.add(diag::LintW241StructuralGuideline, port.location);
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w241_structural_guideline

using namespace lint_w241_structural_guideline;

class LintW241StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW241StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW241StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Output is never set";
    }
    std::string name() const override { return "LintW241StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Output is never set";
    }
};

REGISTER(LintW241StructuralGuideline, LintW241StructuralGuideline, TidyKind::Style)
