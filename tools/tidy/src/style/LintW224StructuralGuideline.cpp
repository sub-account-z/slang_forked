// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w224_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    static bool isMultiBit(const Expression& expr) {
        auto width = expr.type->getBitWidth();
        return width > 1;
    }

    void handle(const ConditionalStatement& stmt) {
        if (!stmt.conditions.empty() && isMultiBit(*stmt.conditions[0].expr)) {
            diags.add(diag::LintW224StructuralGuideline,
                      stmt.conditions[0].expr->sourceRange.start());
        }
    }

    void handle(const ConditionalExpression& expr) {
        if (!expr.conditions.empty() && isMultiBit(*expr.conditions[0].expr)) {
            diags.add(diag::LintW224StructuralGuideline,
                      expr.conditions[0].expr->sourceRange.start());
        }
    }
};

} // namespace lint_w224_structural_guideline

using namespace lint_w224_structural_guideline;

class LintW224StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW224StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW224StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Multi-bit expression found when one-bit expression expected";
    }
    std::string name() const override { return "LintW224StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Multi-bit expression found when one-bit expression expected";
    }
};

REGISTER(LintW224StructuralGuideline, LintW224StructuralGuideline, TidyKind::Style)
