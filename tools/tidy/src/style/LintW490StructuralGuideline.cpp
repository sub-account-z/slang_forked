// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w490_structural_guideline {

// Helper: check if an expression is a compile-time constant
static bool isConstExpr(const Expression& expr) {
    auto* cv = expr.getConstant();
    return cv && *cv;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct ConstCondVisitor : public ASTVisitor<ConstCondVisitor, true, true> {
            bool found = false;
            SourceLocation loc;

            void handle(const ConditionalStatement& stmt) {
                if (found)
                    return;
                for (auto& cond : stmt.conditions) {
                    if (isConstExpr(*cond.expr)) {
                        found = true;
                        loc = stmt.sourceRange.start();
                        return;
                    }
                }
            }

            void handle(const ConditionalExpression& expr) {
                if (found)
                    return;
                for (auto& cond : expr.conditions) {
                    if (isConstExpr(*cond.expr)) {
                        found = true;
                        loc = expr.sourceRange.start();
                        return;
                    }
                }
            }
        };

        ConstCondVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW490StructuralGuideline, v.loc);
    }
};

} // namespace lint_w490_structural_guideline

using namespace lint_w490_structural_guideline;

class LintW490StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW490StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW490StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A control expression/sub-expression is a constant";
    }
    std::string name() const override { return "LintW490StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A control expression/sub-expression is a constant";
    }
};

REGISTER(LintW490StructuralGuideline, LintW490StructuralGuideline, TidyKind::Style)
