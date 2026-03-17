// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/ast/types/Type.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w326_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if ((symbol.flags & VariableFlags::CompilerGenerated) != VariableFlags::None)
            return;

        if (symbol.getType().isEvent())
            diags.add(diag::LintW326StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w326_structural_guideline

using namespace lint_w326_structural_guideline;

class LintW326StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW326StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW326StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Event variable appearing in a posedge/negedge expression";
    }
    std::string name() const override { return "LintW326StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Event variable declarations are not synthesizable";
    }
};

REGISTER(LintW326StructuralGuideline, LintW326StructuralGuideline, TidyKind::Style)
