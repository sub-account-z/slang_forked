// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w66_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct RepeatVisitor : public ASTVisitor<RepeatVisitor, true, true> {
            bool found = false;
            SourceLocation loc;
            void handle(const RepeatLoopStatement& stmt) {
                if (found)
                    return;
                if (!stmt.count.getConstant()) {
                    found = true;
                    loc = stmt.sourceRange.start();
                }
            }
        };

        RepeatVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW66StructuralGuideline, v.loc);
    }
};

} // namespace lint_w66_structural_guideline

using namespace lint_w66_structural_guideline;

class LintW66StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW66StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW66StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a repeat construct has a static control expression";
    }
    std::string name() const override { return "LintW66StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a repeat construct has a static control expression";
    }
};

REGISTER(LintW66StructuralGuideline, LintW66StructuralGuideline, TidyKind::Style)
