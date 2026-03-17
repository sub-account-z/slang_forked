// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace lint_w208_lexical_and_pragma_style {

enum class TranslateDirective { Off, On };

static std::string toLower(std::string_view text) {
    std::string lowered(text);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return char(std::tolower(ch));
    });
    return lowered;
}

static std::optional<std::pair<TranslateDirective, SourceLocation>> findNestedTranslateOn(
    const syntax::SyntaxNode& root) {
    bool translationEnabled = true;

    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::LineComment &&
                trivia.kind != parsing::TriviaKind::BlockComment) {
                continue;
            }

            auto lowered = toLower(trivia.getRawText());
            auto synopsysPos = lowered.find("synopsys");
            if (synopsysPos == std::string::npos)
                continue;

            size_t pos = synopsysPos + std::string_view("synopsys").size();
            while (pos < lowered.size() && std::isspace(static_cast<unsigned char>(lowered[pos])))
                pos++;

            size_t start = pos;
            while (pos < lowered.size() &&
                   (std::isalnum(static_cast<unsigned char>(lowered[pos])) || lowered[pos] == '_')) {
                pos++;
            }

            auto directive = std::string_view(lowered).substr(start, pos - start);
            if (directive != "translate_off" && directive != "translate_on")
                continue;

            auto base = trivia.getExplicitLocation().value_or(it->location());
            auto directiveLocation = SourceLocation(base.buffer(), base.offset() + start);

            if (directive == "translate_off") {
                translationEnabled = false;
                continue;
            }

            if (translationEnabled)
                return std::pair{TranslateDirective::On, directiveLocation};

            translationEnabled = true;
        }
    }

    return std::nullopt;
}

} // namespace lint_w208_lexical_and_pragma_style

using namespace lint_w208_lexical_and_pragma_style;

class LintW208LexicalAndPragmaStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW208LexicalAndPragmaStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto violation = findNestedTranslateOn(tree->root())) {
                diagnostics.add(diag::LintW208LexicalAndPragmaStyle, violation->second);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW208LexicalAndPragmaStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Nested Synopsys translate_on comments";
    }
    std::string name() const override { return "LintW208LexicalAndPragmaStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Nested Synopsys translate_on comments";
    }
};

REGISTER(LintW208LexicalAndPragmaStyle, LintW208LexicalAndPragmaStyle, TidyKind::Style)
