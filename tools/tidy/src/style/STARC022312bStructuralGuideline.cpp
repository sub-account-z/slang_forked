// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022312b_structural_guideline {
struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralDeassignStatement& stmt) {
        diags.add(diag::STARC022312bStructuralGuideline, stmt.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc022312b_structural_guideline

using namespace starc022312b_structural_guideline;

class STARC022312bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022312bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022312bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use deassign statements to release procedural assignments";
    }
    std::string name() const override { return "STARC022312bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects deassign statements in procedural logic";
    }
};

REGISTER(STARC022312bStructuralGuideline, STARC022312bStructuralGuideline, TidyKind::Style)
