// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w289_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct CompVisitor : public ASTVisitor<CompVisitor, true, true> {
            bool found = false;
            SourceLocation loc;
            void handle(const BinaryExpression& expr) {
                if (found)
                    return;
                if (OpInfo::isComparison(expr.op) || OpInfo::isRelational(expr.op)) {
                    if (expr.left().type->isFloating() || expr.right().type->isFloating()) {
                        found = true;
                        loc = expr.sourceRange.start();
                    }
                }
            }
        };

        CompVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW289StructuralGuideline, v.loc);
    }
};

} // namespace lint_w289_structural_guideline

using namespace lint_w289_structural_guideline;

class LintW289StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW289StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW289StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports real operands that are used in logical comparisons";
    }
    std::string name() const override { return "LintW289StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports real operands that are used in logical comparisons";
    }
};

REGISTER(LintW289StructuralGuideline, LintW289StructuralGuideline, TidyKind::Style)
