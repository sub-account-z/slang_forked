// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "AssignmentTypeMatchers.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w312_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (slang::tidy::style::matchesAssignmentConversion(
                expr.left(), expr.right(),
                slang::tidy::style::AssignmentTypeCategory::SingleBitScalar,
                slang::tidy::style::AssignmentTypeCategory::Real)) {
            auto location = slang::tidy::style::getAssignmentLocation(expr, expr.sourceRange.start());
            diags.add(diag::LintW312StructuralGuideline, location);
        }
        visitDefault(expr);
    }
};

} // namespace lint_w312_structural_guideline

using namespace lint_w312_structural_guideline;

class LintW312StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW312StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW312StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Converting real to single bit";
    }
    std::string name() const override { return "LintW312StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Converting real to single bit";
    }
};

REGISTER(LintW312StructuralGuideline, LintW312StructuralGuideline, TidyKind::Style)
