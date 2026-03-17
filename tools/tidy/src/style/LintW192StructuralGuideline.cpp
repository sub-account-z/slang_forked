// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w192_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BlockStatement& block) {
        bool isEmpty = (block.body.kind == StatementKind::Empty);
        if (!isEmpty && block.body.kind == StatementKind::List) {
            auto& list = block.body.as<StatementList>();
            isEmpty = list.list.empty();
        }
        if (isEmpty)
            diags.add(diag::LintW192StructuralGuideline, block.sourceRange.start());
        block.body.visit(*this);
    }
};

} // namespace lint_w192_structural_guideline

using namespace lint_w192_structural_guideline;

class LintW192StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW192StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW192StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Empty block";
    }
    std::string name() const override { return "LintW192StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Empty block";
    }
};

REGISTER(LintW192StructuralGuideline, LintW192StructuralGuideline, TidyKind::Style)
