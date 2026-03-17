// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace pragma_comments {

static bool containsPragmaComment(std::string_view text) {
    std::string lowered(text);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return char(std::tolower(ch));
    });
    return lowered.find("pragma:") != std::string::npos;
}

static std::optional<SourceLocation> findPragmaComment(const syntax::SyntaxNode& root) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::LineComment &&
                trivia.kind != parsing::TriviaKind::BlockComment) {
                continue;
            }

            if (containsPragmaComment(trivia.getRawText()))
                return trivia.getExplicitLocation().value_or(it->location());
        }
    }

    return std::nullopt;
}

} // namespace pragma_comments

using namespace pragma_comments;

class PragmaComments : public TidyCheck {
public:
    [[maybe_unused]] explicit PragmaComments(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findPragmaComment(tree->root()))
                diagnostics.add(diag::PragmaComments, *location);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::PragmaComments; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Detects Pragma Comments";
    }
    std::string name() const override { return "PragmaComments"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Detects Pragma Comments";
    }
};

REGISTER(PragmaComments, PragmaComments, TidyKind::Style)
