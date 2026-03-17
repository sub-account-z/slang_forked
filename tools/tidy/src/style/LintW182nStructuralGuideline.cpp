// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w182n_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        auto name = symbol.primitiveType.name;
        if (name == "cmos" || name == "pmos" || name == "nmos")
            diags.add(diag::LintW182nStructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w182n_structural_guideline

using namespace lint_w182n_structural_guideline;

class LintW182nStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW182nStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW182nStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports MOS switches, such as cmos, pmos, and nmos, that are not synthesizable";
    }
    std::string name() const override { return "LintW182nStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports MOS switches, such as cmos, pmos, and nmos, that are not synthesizable";
    }
};

REGISTER(LintW182nStructuralGuideline, LintW182nStructuralGuideline, TidyKind::Style)
