// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w453_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.items.size() > 32)
            diags.add(diag::LintW453StructuralGuideline, stmt.sourceRange.start());
    }
};

} // namespace lint_w453_structural_guideline

using namespace lint_w453_structural_guideline;

class LintW453StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW453StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW453StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Large case constructs should not be used";
    }
    std::string name() const override { return "LintW453StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Large case constructs should not be used";
    }
};

REGISTER(LintW453StructuralGuideline, LintW453StructuralGuideline, TidyKind::Style)
