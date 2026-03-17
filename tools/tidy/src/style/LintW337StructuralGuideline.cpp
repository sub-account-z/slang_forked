// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w337_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct CaseVisitor : public ASTVisitor<CaseVisitor, true, true> {
            bool found = false;
            SourceLocation loc;
            void handle(const CaseStatement& stmt) {
                if (found)
                    return;
                for (auto& item : stmt.items) {
                    for (auto* expr : item.expressions) {
                        // Flag real/floating-point case labels
                        if (expr->type->isFloating()) {
                            found = true;
                            loc = expr->sourceRange.start();
                            return;
                        }
                    }
                }
            }
        };

        CaseVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW337StructuralGuideline, v.loc);
    }
};

} // namespace lint_w337_structural_guideline

using namespace lint_w337_structural_guideline;

class LintW337StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW337StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW337StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports illegal case construct labels";
    }
    std::string name() const override { return "LintW337StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports illegal case construct labels";
    }
};

REGISTER(LintW337StructuralGuideline, LintW337StructuralGuideline, TidyKind::Style)
