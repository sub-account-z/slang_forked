// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace check_synth_pragma {

static std::string lowercase(std::string_view text) {
    std::string lowered(text);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return char(std::tolower(ch));
    });

    return lowered;
}

static std::optional<std::pair<size_t, std::string_view>> findTranslateDirective(
    std::string_view text) {
    constexpr std::array directives = {
        std::string_view("translate_off"),
        std::string_view("translate_on"),
    };

    std::optional<std::pair<size_t, std::string_view>> best;
    for (auto directive : directives) {
        auto pos = text.find(directive);
        if (pos == std::string_view::npos)
            continue;

        if (!best || pos < best->first)
            best = std::pair(pos, directive);
    }

    return best;
}

static std::optional<std::pair<size_t, std::string_view>> findPragmaFamily(
    std::string_view text, size_t directivePos) {
    size_t pos = directivePos;
    while (pos > 0 && std::isspace(static_cast<unsigned char>(text[pos - 1])))
        pos--;

    size_t end = pos;
    while (pos > 0 &&
           (std::isalnum(static_cast<unsigned char>(text[pos - 1])) || text[pos - 1] == '_')) {
        pos--;
    }

    if (pos == end)
        return std::nullopt;

    return std::pair(pos, text.substr(pos, end - pos));
}

static bool isDefaultPragmaFamily(std::string_view family) {
    return family == "synopsys" || family == "pragma";
}

static std::optional<SourceLocation> findUnsupportedTranslatePragma(const syntax::SyntaxNode& root) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::LineComment &&
                trivia.kind != parsing::TriviaKind::BlockComment) {
                continue;
            }

            auto lowered = lowercase(trivia.getRawText());
            auto directive = findTranslateDirective(lowered);
            if (!directive)
                continue;

            auto family = findPragmaFamily(lowered, directive->first);
            if (!family || isDefaultPragmaFamily(family->second))
                continue;

            auto base = trivia.getExplicitLocation().value_or(it->location());
            return SourceLocation(base.buffer(), base.offset() + family->first);
        }
    }

    return std::nullopt;
}

} // namespace check_synth_pragma

using namespace check_synth_pragma;

class CheckSynthPragma : public TidyCheck {
public:
    [[maybe_unused]] explicit CheckSynthPragma(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUnsupportedTranslatePragma(tree->root()))
                diagnostics.add(diag::CheckSynthPragma, *location);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::CheckSynthPragma; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Pragma option must be set on the command line if translate_on/off blocks are present in a testcase";
    }
    std::string name() const override { return "CheckSynthPragma"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Pragma option must be set on the command line if translate_on/off blocks are present in a testcase";
    }
};

REGISTER(CheckSynthPragma, CheckSynthPragma, TidyKind::Style)
