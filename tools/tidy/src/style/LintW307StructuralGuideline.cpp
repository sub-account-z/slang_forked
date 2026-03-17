// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "AssignmentTypeMatchers.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w307_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* expr = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!expr)
            return;

        if (slang::tidy::style::matchesAssignmentConversion(
                expr->left(), expr->right(),
                slang::tidy::style::AssignmentTypeCategory::Real,
                slang::tidy::style::AssignmentTypeCategory::MultiBitScalarVector)) {
            auto location = slang::tidy::style::getAssignmentLocation(*expr, symbol.location);
            diags.add(diag::LintW307StructuralGuideline, location);
        }
    }

    void handle(const AssignmentExpression& expr) {
        if (slang::tidy::style::matchesAssignmentConversion(
                expr.left(), expr.right(),
                slang::tidy::style::AssignmentTypeCategory::Real,
                slang::tidy::style::AssignmentTypeCategory::MultiBitScalarVector)) {
            auto location = slang::tidy::style::getAssignmentLocation(expr, expr.sourceRange.start());
            diags.add(diag::LintW307StructuralGuideline, location);
        }
        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w307_structural_guideline

using namespace lint_w307_structural_guideline;

class LintW307StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW307StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW307StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Converting unsigned (reg type) to real";
    }
    std::string name() const override { return "LintW307StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Converting unsigned (reg type) to real";
    }
};

REGISTER(LintW307StructuralGuideline, LintW307StructuralGuideline, TidyKind::Style)
