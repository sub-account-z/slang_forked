// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <array>

using namespace slang;
using namespace slang::ast;

namespace lint_w107_structural_guideline {

static bool isRestrictedPrimitive(std::string_view name) {
    static constexpr std::array gateNames = {"and", "or", "xor", "nand", "nor", "xnor"};
    return std::find(gateNames.begin(), gateNames.end(), name) != gateNames.end();
}

static bool isBusConnection(const Expression& expr) {
    const Expression* candidate = &expr;
    if (candidate->kind == ExpressionKind::Conversion) {
        auto& conv = candidate->as<ConversionExpression>();
        if (conv.isImplicit())
            candidate = &conv.operand();
    }

    return candidate->type->getSelectableWidth() > 1;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isRestrictedPrimitive(symbol.primitiveType.name))
            return;

        for (const auto* connection : symbol.getPortConnections()) {
            if (!connection || !isBusConnection(*connection))
                continue;

            auto location = getExpressionSourceLocation(*connection).value_or(symbol.location);
            diags.add(diag::LintW107StructuralGuideline, location);
            return;
        }
    }
};

} // namespace lint_w107_structural_guideline

using namespace lint_w107_structural_guideline;

class LintW107StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW107StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW107StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not make bus connections to primitive gates (and, or, xor, nand, nor, xnor)";
    }
    std::string name() const override { return "LintW107StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not make bus connections to primitive gates (and, or, xor, nand, nor, xnor)";
    }
};

REGISTER(LintW107StructuralGuideline, LintW107StructuralGuideline, TidyKind::Style)
