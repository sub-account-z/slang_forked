// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "AssignmentTypeMatchers.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w311_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (slang::tidy::style::matchesAssignmentConversion(
                expr.left(), expr.right(),
                slang::tidy::style::AssignmentTypeCategory::MultiBitScalarVector,
                slang::tidy::style::AssignmentTypeCategory::Real)) {
            auto location = slang::tidy::style::getAssignmentLocation(expr, expr.sourceRange.start());
            diags.add(diag::LintW311StructuralGuideline, location);
        }
        visitDefault(expr);
    }
};

} // namespace lint_w311_structural_guideline

using namespace lint_w311_structural_guideline;

class LintW311StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW311StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW311StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Converting real to unsigned (reg type)";
    }
    std::string name() const override { return "LintW311StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Converting real to unsigned (reg type)";
    }
};

REGISTER(LintW311StructuralGuideline, LintW311StructuralGuideline, TidyKind::Style)
