// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w421_procedural_assignment_style {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
    NEEDS_SKIP_SYMBOL(symbol)
    if (symbol.procedureKind == slang::ast::ProceduralBlockKind::Always) {
        auto& body = symbol.getBody();
        if (body.kind != slang::ast::StatementKind::Timed)
            diags.add(diag::LintW421ProceduralAssignmentStyle, symbol.location);
    }
}
};

} // namespace lint_w421_procedural_assignment_style

using namespace lint_w421_procedural_assignment_style;

class LintW421ProceduralAssignmentStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW421ProceduralAssignmentStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW421ProceduralAssignmentStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports “always” or “process” constructs that do not have an event control";
    }
    std::string name() const override { return "LintW421ProceduralAssignmentStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports “always” or “process” constructs that do not have an event control";
    }
};

REGISTER(LintW421ProceduralAssignmentStyle, LintW421ProceduralAssignmentStyle, TidyKind::Style)
