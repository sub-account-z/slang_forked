// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w339a_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (expr.op == BinaryOperator::CaseEquality ||
            expr.op == BinaryOperator::CaseInequality) {
            diags.add(diag::LintW339aStructuralGuideline, expr.sourceRange.start());
        }
    }
};

} // namespace lint_w339a_structural_guideline

using namespace lint_w339a_structural_guideline;

class LintW339aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW339aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW339aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Case equal operator (===) and case not equal (!==) operators may not be synthesizable";
    }
    std::string name() const override { return "LintW339aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Case equal operator (===) and case not equal (!==) operators may not be synthesizable";
    }
};

REGISTER(LintW339aStructuralGuideline, LintW339aStructuralGuideline, TidyKind::Style)
