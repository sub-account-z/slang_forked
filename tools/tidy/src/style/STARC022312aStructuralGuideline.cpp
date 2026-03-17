// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/MiscStatements.h"

using namespace slang;
using namespace slang::ast;

namespace starc022312a_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralAssignStatement& statement) {
        diags.add(diag::STARC022312aStructuralGuideline, statement.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc022312a_structural_guideline

using namespace starc022312a_structural_guideline;

class STARC022312aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022312aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022312aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use procedural assign statements inside procedural logic";
    }
    std::string name() const override { return "STARC022312aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects quasi-continuous assign statements in procedural blocks";
    }
};

REGISTER(STARC022312aStructuralGuideline, STARC022312aStructuralGuideline, TidyKind::Style)
