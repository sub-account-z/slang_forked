// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace starc0221014b_structural_guideline {

static std::string getExpressionText(const SourceManager& sourceManager, SourceRange range) {
    auto textBuffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > textBuffer.size())
        return {};
    return std::string(textBuffer.substr(startOffset, endOffset - startOffset));
}

static std::string extractLiteralDigits(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    auto quote = text.find('\'');
    if (quote != std::string::npos) {
        auto pos = quote + 1;
        if (pos < text.size() && text[pos] == 's')
            pos++;
        if (pos < text.size())
            pos++;
        text = text.substr(pos);
    }

    text.erase(std::remove_if(text.begin(), text.end(), [](unsigned char ch) {
        return ch == '_' || std::isspace(ch);
    }), text.end());
    return text;
}

static bool isMixedUnknownLiteral(const Expression& expr, const SourceManager& sourceManager) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (unwrapped.kind != ExpressionKind::IntegerLiteral)
        return false;

    auto text = extractLiteralDigits(getExpressionText(sourceManager, unwrapped.sourceRange));
    if (text.empty())
        return false;

    bool hasUnknown = false;
    bool hasKnown = false;
    for (char ch : text) {
        if (ch == 'x' || ch == 'z' || ch == '?')
            hasUnknown = true;
        else if (std::isalnum(static_cast<unsigned char>(ch)))
            hasKnown = true;
    }
    return hasUnknown && hasKnown;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (expr.op != BinaryOperator::Equality && expr.op != BinaryOperator::Inequality &&
            expr.op != BinaryOperator::CaseEquality && expr.op != BinaryOperator::CaseInequality &&
            expr.op != BinaryOperator::WildcardEquality &&
            expr.op != BinaryOperator::WildcardInequality) {
            visitDefault(expr);
            return;
        }

        if (isMixedUnknownLiteral(expr.left(), *sourceManager) ||
            isMixedUnknownLiteral(expr.right(), *sourceManager)) {
            diags.add(diag::STARC0221014bStructuralGuideline, expr.sourceRange.start());
            return;
        }

        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0221014b_structural_guideline

using namespace starc0221014b_structural_guideline;

class STARC0221014bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0221014bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0221014bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not compare signals against literals that mix known bits with X, Z, or ? bits";
    }
    std::string name() const override { return "STARC0221014bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects equality checks against partially unknown literal values";
    }
};

REGISTER(STARC0221014bStructuralGuideline, STARC0221014bStructuralGuideline, TidyKind::Style)
