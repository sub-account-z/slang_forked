// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "AssignmentTypeMatchers.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w306_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (slang::tidy::style::matchesAssignmentConversion(
                expr.left(), expr.right(), slang::tidy::style::AssignmentTypeCategory::Real,
                slang::tidy::style::AssignmentTypeCategory::Integer)) {
            auto location = slang::tidy::style::getAssignmentLocation(expr, expr.sourceRange.start());
            diags.add(diag::LintW306StructuralGuideline, location);
        }
        visitDefault(expr);
    }
};

} // namespace lint_w306_structural_guideline

using namespace lint_w306_structural_guideline;

class LintW306StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW306StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW306StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Converting integer to real";
    }
    std::string name() const override { return "LintW306StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Converting integer to real";
    }
};

REGISTER(LintW306StructuralGuideline, LintW306StructuralGuideline, TidyKind::Style)
