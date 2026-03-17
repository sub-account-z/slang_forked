// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w164c_structural_guideline {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        for (auto& member : symbol.members()) {
            if (member.kind == SymbolKind::ContinuousAssign) {
                auto& ca = member.as<ContinuousAssignSymbol>();
                auto& assignment = ca.getAssignment();
                if (assignment.kind == ExpressionKind::Assignment)
                    checkWidthMismatch(assignment.as<AssignmentExpression>());
            }
        }
    }

    void checkWidthMismatch(const AssignmentExpression& expr) {
        if (!expr.left().type->isIntegral())
            return;
        auto lhsWidth = expr.left().type->getBitWidth();
        auto rhsWidth = unwrapConversions(expr.right()).type->getBitWidth();
        if (lhsWidth > 0 && rhsWidth > 0 && lhsWidth > rhsWidth)
            diags.add(diag::LintW164cStructuralGuideline, expr.sourceRange.start());
    }
};

} // namespace lint_w164c_structural_guideline

using namespace lint_w164c_structural_guideline;

class LintW164cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW164cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW164cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "LHS width is greater than RHS width of assignment (Extension)";
    }
    std::string name() const override { return "LintW164cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "LHS width is greater than RHS width of assignment (Extension)";
    }
};

REGISTER(LintW164cStructuralGuideline, LintW164cStructuralGuideline, TidyKind::Style)
