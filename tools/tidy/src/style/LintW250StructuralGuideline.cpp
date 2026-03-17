// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w250_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct DisableVisitor : public ASTVisitor<DisableVisitor, true, true> {
            bool found = false;
            SourceLocation loc;
            void handle(const DisableStatement& stmt) {
                if (!found) {
                    found = true;
                    loc = stmt.sourceRange.start();
                }
            }
        };

        DisableVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW250StructuralGuideline, v.loc);
    }
};

} // namespace lint_w250_structural_guideline

using namespace lint_w250_structural_guideline;

class LintW250StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW250StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW250StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports disable statements that are not synthesizable";
    }
    std::string name() const override { return "LintW250StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports disable statements that are not synthesizable";
    }
};

REGISTER(LintW250StructuralGuideline, LintW250StructuralGuideline, TidyKind::Style)
