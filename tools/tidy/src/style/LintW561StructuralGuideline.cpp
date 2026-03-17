// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w561_structural_guideline {

static bool isZeroWidthBasedLiteral(const slang::syntax::ExpressionSyntax* syntax) {
    if (!syntax || syntax->kind != slang::syntax::SyntaxKind::IntegerVectorExpression)
        return false;

    auto& literal = syntax->as<slang::syntax::IntegerVectorExpressionSyntax>();
    return literal.size.rawText() == "0";
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const IntegerLiteral& literal) {
        if (isZeroWidthBasedLiteral(literal.syntax))
            diags.add(diag::LintW561StructuralGuideline, literal.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w561_structural_guideline

using namespace lint_w561_structural_guideline;

class LintW561StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW561StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW561StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A zero-width-based number may be evaluated as 32-bit number";
    }
    std::string name() const override { return "LintW561StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A zero-width-based number may be evaluated as 32-bit number";
    }
};

REGISTER(LintW561StructuralGuideline, LintW561StructuralGuideline, TidyKind::Style)
