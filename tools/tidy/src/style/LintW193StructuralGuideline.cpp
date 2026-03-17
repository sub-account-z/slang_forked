// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w193_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const EmptyStatement& stmt) {
        diags.add(diag::LintW193StructuralGuideline, stmt.sourceRange.start());
    }
};

} // namespace lint_w193_structural_guideline

using namespace lint_w193_structural_guideline;

class LintW193StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW193StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW193StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Empty statement";
    }
    std::string name() const override { return "LintW193StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Empty statement";
    }
};

REGISTER(LintW193StructuralGuideline, LintW193StructuralGuideline, TidyKind::Style)
