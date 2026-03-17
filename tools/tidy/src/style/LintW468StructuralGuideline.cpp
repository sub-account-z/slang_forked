// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <bit>

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w468_structural_guideline {

static uint32_t requiredIndexBits(const ConstantRange& range) {
    uint32_t width = static_cast<uint32_t>(range.width());
    return width <= 1 ? 1u : std::bit_width(width - 1);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const ElementSelectExpression& expr) {
        auto& valueType = expr.value().type->getCanonicalType();
        if (!valueType.hasFixedRange())
            return;

        auto& indexType = expr.selector().type->getCanonicalType();
        if (!indexType.isIntegral())
            return;

        uint32_t actualBits = indexType.getBitWidth();
        uint32_t neededBits = requiredIndexBits(valueType.getFixedRange());
        if (actualBits < neededBits)
            diags.add(diag::LintW468StructuralGuideline, expr.selector().sourceRange.start());
    }
};

} // namespace lint_w468_structural_guideline

using namespace lint_w468_structural_guideline;

class LintW468StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW468StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW468StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Index variable is too short";
    }
    std::string name() const override { return "LintW468StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Index variable is too short";
    }
};

REGISTER(LintW468StructuralGuideline, LintW468StructuralGuideline, TidyKind::Style)
