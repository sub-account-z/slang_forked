// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w69_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (!stmt.defaultCase)
            diags.add(diag::LintW69StructuralGuideline, stmt.sourceRange.start());
    }
};

} // namespace lint_w69_structural_guideline

using namespace lint_w69_structural_guideline;

class LintW69StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW69StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW69StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a case statement specifies all possible cases and has a default clause";
    }
    std::string name() const override { return "LintW69StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a case statement specifies all possible cases and has a default clause";
    }
};

REGISTER(LintW69StructuralGuideline, LintW69StructuralGuideline, TidyKind::Style)
