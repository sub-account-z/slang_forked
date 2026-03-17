// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace lint_w464_unrecognized_synthesis_directive {

static bool isRecognizedDirective(std::string_view directive) {
    static constexpr std::string_view known[] = {
        "translate_off",
        "translate_on",
        "full_case",
        "parallel_case",
        "sync_set_reset",
    };

    for (auto knownDirective : known) {
        if (directive == knownDirective)
            return true;
    }

    return false;
}

static std::optional<SourceLocation> findUnrecognizedDirective(const syntax::SyntaxNode& root) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::LineComment &&
                trivia.kind != parsing::TriviaKind::BlockComment) {
                continue;
            }

            auto text = trivia.getRawText();
            std::string lowered(text);
            std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
                return char(std::tolower(ch));
            });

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

            if (start == pos)
                continue;

            auto directive = std::string_view(lowered).substr(start, pos - start);
            if (isRecognizedDirective(directive))
                continue;

            auto base = trivia.getExplicitLocation().value_or(it->location());
            return SourceLocation(base.buffer(), base.offset() + start);
        }
    }

    return std::nullopt;
}

} // namespace lint_w464_unrecognized_synthesis_directive

using namespace lint_w464_unrecognized_synthesis_directive;

class LintW464UnrecognizedSynthesisDirective : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW464UnrecognizedSynthesisDirective(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUnrecognizedDirective(tree->root())) {
                diagnostics.add(diag::LintW464UnrecognizedSynthesisDirective, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW464UnrecognizedSynthesisDirective; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Unrecognized synthesis directive used in the design";
    }
    std::string name() const override { return "LintW464UnrecognizedSynthesisDirective"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Unrecognized synthesis directive used in the design";
    }
};

REGISTER(LintW464UnrecognizedSynthesisDirective, LintW464UnrecognizedSynthesisDirective,
         TidyKind::Synthesis)
