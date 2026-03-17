// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022713a_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysComb)
            return;

        bool missingElse = false;
        SourceLocation location = symbol.location;
        symbol.visitStmts(makeVisitor([&](auto&, const ConditionalStatement& stmt) {
            if (!stmt.ifFalse && !missingElse) {
                missingElse = true;
                location = stmt.sourceRange.start();
            }
        }));

        if (missingElse)
            diags.add(diag::STARC022713aStructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022713a_structural_guideline

using namespace starc022713a_structural_guideline;

class STARC022713aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022713aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022713aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Combinational if statements should include a matching else branch";
    }
    std::string name() const override { return "STARC022713aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects always_comb conditional trees that leave paths without an else assignment";
    }
};

REGISTER(STARC022713aStructuralGuideline, STARC022713aStructuralGuideline, TidyKind::Style)
