// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022512_structural_guideline {

static std::string_view getExpressionText(const SourceManager& sourceManager, SourceRange range) {
    auto textBuffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > textBuffer.size())
        return {};
    return textBuffer.substr(startOffset, endOffset - startOffset);
}

static bool isHighZLiteral(const Expression& expr, const SourceManager& sourceManager) {
    auto text = getExpressionText(sourceManager, expr.sourceRange);
    if (text.empty())
        return false;

    bool sawZ = false;
    for (char ch : text) {
        if (ch == 'z' || ch == 'Z' || ch == '?')
            sawZ = true;
        else if (!std::isspace(static_cast<unsigned char>(ch)) && ch != '\'' && ch != 's' &&
                 ch != 'S' && ch != 'b' && ch != 'B' && ch != '_' && !std::isdigit(static_cast<unsigned char>(ch)))
            return false;
    }

    return sawZ;
}

static bool isSimpleEnableExpr(const Expression& expr) {
    return ValueExpressionBase::isKind(expr.kind) || ElementSelectExpression::isKind(expr.kind) ||
           RangeSelectExpression::isKind(expr.kind) || MemberAccessExpression::isKind(expr.kind);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ConditionalExpression& expr) {
        if (expr.conditions.empty())
            return;

        const auto& cond = *expr.conditions[0].expr;
        bool hasHighZBranch = isHighZLiteral(expr.left(), *sourceManager) ||
                              isHighZLiteral(expr.right(), *sourceManager);
        if (hasHighZBranch && !isSimpleEnableExpr(cond))
            diags.add(diag::STARC022512StructuralGuideline, cond.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022512_structural_guideline

using namespace starc022512_structural_guideline;

class STARC022512StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022512StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022512StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Tristate enable conditions should be simple signal expressions";
    }
    std::string name() const override { return "STARC022512StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects logic expressions in tristate enable conditions";
    }
};

REGISTER(STARC022512StructuralGuideline, STARC022512StructuralGuideline, TidyKind::Style)
