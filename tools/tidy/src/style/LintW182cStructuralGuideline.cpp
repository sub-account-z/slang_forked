// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w182c_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto& type = symbol.getType().getCanonicalType();
        if (type.kind == SymbolKind::PredefinedIntegerType) {
            auto& pit = type.as<PredefinedIntegerType>();
            if (pit.integerKind == PredefinedIntegerType::Time)
                diags.add(diag::LintW182cStructuralGuideline, symbol.location);
        }
    }
};

} // namespace lint_w182c_structural_guideline

using namespace lint_w182c_structural_guideline;

class LintW182cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW182cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW182cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the time declarations which are not synthesizable";
    }
    std::string name() const override { return "LintW182cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the time declarations which are not synthesizable";
    }
};

REGISTER(LintW182cStructuralGuideline, LintW182cStructuralGuideline, TidyKind::Style)
