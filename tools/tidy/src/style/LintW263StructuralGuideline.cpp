// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/ConversionExpression.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w263_structural_guideline {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

static bitwidth_t getComparableWidth(const Expression& expr) {
    auto& unwrapped = unwrapConversions(expr);
    auto width = unwrapped.type->getBitWidth();
    if (width > 0)
        return width;

    auto effectiveWidth = unwrapped.getEffectiveWidth();
    return effectiveWidth.value_or(0);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        auto selWidth = getComparableWidth(stmt.expr);
        if (selWidth == 0)
            return;

        for (auto& item : stmt.items) {
            for (auto* itemExpr : item.expressions) {
                auto itemWidth = getComparableWidth(*itemExpr);
                if (itemWidth > 0 && itemWidth != selWidth) {
                    diags.add(diag::LintW263StructuralGuideline, stmt.sourceRange.start());
                    return;
                }
            }
        }
    }
};

} // namespace lint_w263_structural_guideline

using namespace lint_w263_structural_guideline;

class LintW263StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW263StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW263StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports a case expression width that does not match case select expression width";
    }
    std::string name() const override { return "LintW263StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports a case expression width that does not match case select expression width";
    }
};

REGISTER(LintW263StructuralGuideline, LintW263StructuralGuideline, TidyKind::Style)
