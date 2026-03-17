// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w576_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (expr.op != BinaryOperator::LogicalAnd && expr.op != BinaryOperator::LogicalOr)
            return;

        if (expr.left().type->getBitWidth() <= 1 && expr.right().type->getBitWidth() <= 1)
            return;

        diags.add(diag::LintW576StructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w576_structural_guideline

using namespace lint_w576_structural_guideline;

class LintW576StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW576StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW576StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Logical operation on a vector";
    }
    std::string name() const override { return "LintW576StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Logical operation on a vector";
    }
};

REGISTER(LintW576StructuralGuideline, LintW576StructuralGuideline, TidyKind::Style)
