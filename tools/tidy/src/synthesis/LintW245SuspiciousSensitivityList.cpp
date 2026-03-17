// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

#include "slang/text/SourceManager.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace lint_w245_suspicious_sensitivity_list {

static bool rangeContainsBitwiseSeparator(const syntax::SyntaxNode& root, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return false;

    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        auto offset = it->location().offset();
        if (offset > endOffset)
            break;
        if (offset < startOffset)
            continue;

        if (it->kind == parsing::TokenKind::Or || it->kind == parsing::TokenKind::DoubleOr)
            return true;
    }

    return false;
}

static bool rangeTextContainsBitwiseSeparator(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return false;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return false;

    auto text = buffer.substr(startOffset, endOffset - startOffset);
    return text.find("||") != std::string_view::npos || text.find('|') != std::string_view::npos;
}

static std::string stripComments(std::string_view text) {
    std::string result;
    result.reserve(text.size());

    bool inLineComment = false;
    bool inBlockComment = false;
    for (size_t i = 0; i < text.size(); ++i) {
        if (inLineComment) {
            if (text[i] == '\n') {
                inLineComment = false;
                result.push_back(text[i]);
            }
            continue;
        }

        if (inBlockComment) {
            if (text[i] == '*' && i + 1 < text.size() && text[i + 1] == '/') {
                inBlockComment = false;
                ++i;
            }
            continue;
        }

        if (text[i] == '/' && i + 1 < text.size()) {
            if (text[i + 1] == '/') {
                inLineComment = true;
                ++i;
                continue;
            }
            if (text[i + 1] == '*') {
                inBlockComment = true;
                ++i;
                continue;
            }
        }

        result.push_back(text[i]);
    }

    return result;
}

static bool syntaxTextHasSuspiciousSensitivityList(const SourceManager& sourceManager,
                                                   const syntax::SyntaxNode& syntax) {
    auto range = syntax.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return false;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return false;

    auto text = stripComments(buffer.substr(startOffset, endOffset - startOffset));
    return std::regex_search(text, std::regex(R"(@\s*\([^)]*\|\|?[^)]*\))"));
}

static bool hasBitwiseSensitivitySeparator(const TimedStatement& timed, const syntax::SyntaxNode& root) {
    auto hasBitwiseOr = [](const SignalEventControl& control) {
        auto& expr = control.expr.unwrapImplicitConversions();
        auto* binary = expr.as_if<BinaryExpression>();
        if (!binary)
            return false;

        return binary->op == BinaryOperator::BinaryOr ||
               binary->op == BinaryOperator::LogicalOr;
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return hasBitwiseOr(timed.timing.as<SignalEventControl>()) ||
               rangeContainsBitwiseSeparator(root, timed.timing.sourceRange);

    if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                hasBitwiseOr(event->as<SignalEventControl>())) {
                return true;
            }
        }

        return rangeContainsBitwiseSeparator(root, timed.timing.sourceRange);
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always) {
            return;
        }

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto* syntax = symbol.getSyntax();
        if (!syntax)
            return;

        if (hasBitwiseSensitivitySeparator(body.as<TimedStatement>(), *syntax)) {
            diags.add(diag::LintW245SuspiciousSensitivityList, symbol.location);
            return;
        }

        auto sourceManager = Registry::getSourceManager();
        if (sourceManager && rangeTextContainsBitwiseSeparator(*sourceManager,
                                                               body.as<TimedStatement>().timing.sourceRange)) {
            diags.add(diag::LintW245SuspiciousSensitivityList, symbol.location);
            return;
        }

        if (sourceManager && syntaxTextHasSuspiciousSensitivityList(*sourceManager, *syntax)) {
            diags.add(diag::LintW245SuspiciousSensitivityList, symbol.location);
        }
    }
};

} // namespace lint_w245_suspicious_sensitivity_list

using namespace lint_w245_suspicious_sensitivity_list;

class LintW245SuspiciousSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW245SuspiciousSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (!diagnostics.empty())
            return false;

        if (auto sm = root.getCompilation().getSourceManager()) {
            std::smatch match;
            static const std::regex suspiciousSensitivity(R"(@\s*\([^)]*\|\|?[^)]*\))",
                                                          std::regex::icase);
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                auto range = tree->root().sourceRange();
                if (!range.start().valid() || range.start().buffer() != range.end().buffer())
                    continue;

                auto buffer = range.start().buffer();
                auto text = stripComments(sm->getSourceText(buffer));
                if (std::regex_search(text, match, suspiciousSensitivity)) {
                    diagnostics.add(diag::LintW245SuspiciousSensitivityList,
                                    SourceLocation(buffer, size_t(match.position())));
                    break;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW245SuspiciousSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Probably intended \"or\", not \"|\" or \"||\" in sensitivity list"; }
    std::string name() const override { return "LintW245SuspiciousSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Probably intended \"or\", not \"|\" or \"||\" in sensitivity list"; }
};

REGISTER(LintW245SuspiciousSensitivityList, LintW245SuspiciousSensitivityList, TidyKind::Synthesis)
