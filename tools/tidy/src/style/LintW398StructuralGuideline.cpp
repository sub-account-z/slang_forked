// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w398_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        // Check for casex (wildcard matching creates overlapping choices)
        if (stmt.condition == CaseStatementCondition::WildcardXOrZ) {
            diags.add(diag::LintW398StructuralGuideline, stmt.sourceRange.start());
            return;
        }
        // Check for duplicate case item expressions
        std::vector<const Expression*> allExprs;
        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                for (auto* prev : allExprs) {
                    if (expr->isEquivalentTo(*prev)) {
                        diags.add(diag::LintW398StructuralGuideline,
                                  stmt.sourceRange.start());
                        return;
                    }
                }
                allExprs.push_back(expr);
            }
        }
    }
};

} // namespace lint_w398_structural_guideline

using namespace lint_w398_structural_guideline;

class LintW398StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW398StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW398StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports a case choice when it is covered more than once in a case statement";
    }
    std::string name() const override { return "LintW398StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports a case choice when it is covered more than once in a case statement";
    }
};

REGISTER(LintW398StructuralGuideline, LintW398StructuralGuideline, TidyKind::Style)
