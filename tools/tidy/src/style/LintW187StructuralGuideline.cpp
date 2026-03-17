// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w187_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* syntaxNode = symbol.getDefinition().getSyntax();
        if (!syntaxNode)
            return;

        struct CaseVisitor : public syntax::SyntaxVisitor<CaseVisitor> {
            bool found = false;
            SourceLocation loc;
            void handle(const syntax::CaseStatementSyntax& caseSyntax) {
                if (found)
                    return;
                bool seenDefault = false;
                for (auto* item : caseSyntax.items) {
                    if (item->kind == syntax::SyntaxKind::DefaultCaseItem) {
                        seenDefault = true;
                    }
                    else if (seenDefault) {
                        // A non-default item appears after default
                        found = true;
                        loc = caseSyntax.caseKeyword.location();
                        return;
                    }
                }
            }
        };

        CaseVisitor v;
        syntaxNode->visit(v);
        if (v.found)
            diags.add(diag::LintW187StructuralGuideline, v.loc);
    }
};

} // namespace lint_w187_structural_guideline

using namespace lint_w187_structural_guideline;

class LintW187StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW187StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW187StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The 'default' or 'others' clause should be the last clause in a case statement";
    }
    std::string name() const override { return "LintW187StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The 'default' or 'others' clause should be the last clause in a case statement";
    }
};

REGISTER(LintW187StructuralGuideline, LintW187StructuralGuideline, TidyKind::Style)
