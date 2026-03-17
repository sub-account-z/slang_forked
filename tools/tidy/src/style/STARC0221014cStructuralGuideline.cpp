// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace starc0221014c_structural_guideline {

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

static bool containsUnknownLiteral(const Expression& expr, const SourceManager& sourceManager) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (unwrapped.kind != ExpressionKind::IntegerLiteral)
        return false;

    auto text = extractLiteralDigits(getExpressionText(sourceManager, unwrapped.sourceRange));
    return std::any_of(text.begin(), text.end(), [](char ch) {
        return ch == 'x' || ch == 'z' || ch == '?';
    });
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                if (containsUnknownLiteral(*expr, *sourceManager)) {
                    diags.add(diag::STARC0221014cStructuralGuideline, expr->sourceRange.start());
                    return;
                }
            }
        }

        visitDefault(stmt);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0221014c_structural_guideline

using namespace starc0221014c_structural_guideline;

class STARC0221014cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0221014cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0221014cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signals must not be compared with values containing X or Z or ? in case statements. (Verilog)";
    }
    std::string name() const override { return "STARC0221014cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Signals must not be compared with values containing X or Z or ? in case statements. (Verilog)";
    }
};

REGISTER(STARC0221014cStructuralGuideline, STARC0221014cStructuralGuideline, TidyKind::Style)
