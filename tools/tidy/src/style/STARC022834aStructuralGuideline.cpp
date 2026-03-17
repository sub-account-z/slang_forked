// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc022834a_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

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

static bool isPureUnknownLiteral(const Expression& expr, const SourceManager& sourceManager) {
    auto text = extractLiteralDigits(getExpressionText(sourceManager, expr.sourceRange));
    if (text.empty())
        return false;

    bool hasUnknown = false;
    for (char ch : text) {
        if (ch == 'x' || ch == 'z' || ch == '?')
            hasUnknown = true;
        else if (std::isalnum(static_cast<unsigned char>(ch)))
            return false;
    }
    return hasUnknown;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_set<const ValueSymbol*> unknownDefaultSignals;

    void handle(const CaseStatement& stmt) {
        if (!stmt.defaultCase)
            return;

        stmt.defaultCase->visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            auto* lhs = getBaseValueSymbol(expr.left());
            if (lhs && isPureUnknownLiteral(expr.right(), *sourceManager))
                unknownDefaultSignals.emplace(lhs);
        }));
    }

    void handle(const ConditionalStatement& stmt) {
        for (auto& condition : stmt.conditions) {
            auto* value = condition.expr ? getBaseValueSymbol(*condition.expr) : nullptr;
            if (value && unknownDefaultSignals.count(value)) {
                diags.add(diag::STARC022834aStructuralGuideline, condition.expr->sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022834a_structural_guideline

using namespace starc022834a_structural_guideline;

class STARC022834aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022834aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022834aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signals assigned don't-care values in a case default branch must not feed later if conditions";
    }
    std::string name() const override { return "STARC022834aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects if conditions that reuse signals driven to unknown values in case defaults";
    }
};

REGISTER(STARC022834aStructuralGuideline, STARC022834aStructuralGuideline, TidyKind::Style)
