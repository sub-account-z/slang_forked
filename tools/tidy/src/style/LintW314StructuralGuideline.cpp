// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "AssignmentTypeMatchers.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w314_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    bool isMultiBitToSingleBit(const AssignmentExpression& expr) const {
        return slang::tidy::style::isSingleBitScalarExpr(expr.left()) &&
               slang::tidy::style::isMultiBitIntegralExpr(expr.right());
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* expr = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!expr)
            return;

        if (isMultiBitToSingleBit(*expr)) {
            auto location = slang::tidy::style::getAssignmentLocation(*expr, symbol.location);
            diags.add(diag::LintW314StructuralGuideline, location);
        }
    }

    void handle(const AssignmentExpression& expr) {
        if (isMultiBitToSingleBit(expr)) {
            auto location = slang::tidy::style::getAssignmentLocation(expr, expr.sourceRange.start());
            diags.add(diag::LintW314StructuralGuideline, location);
        }
        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w314_structural_guideline

using namespace lint_w314_structural_guideline;

class LintW314StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW314StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW314StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Converting multi-bit reg type to single bit";
    }
    std::string name() const override { return "LintW314StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Converting multi-bit reg type to single bit";
    }
};

REGISTER(LintW314StructuralGuideline, LintW314StructuralGuideline, TidyKind::Style)
