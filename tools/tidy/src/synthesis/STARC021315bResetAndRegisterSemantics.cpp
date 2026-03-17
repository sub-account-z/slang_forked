// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <array>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace starc021315b_reset_and_register_semantics {

static bool matchesDirective(std::string_view directive) {
    static constexpr std::array<std::string_view, 3> names = {
        "async_set_reset",
        "async_set",
        "async_reset",
    };

    for (auto name : names) {
        if (directive == name)
            return true;
    }

    return false;
}

static std::optional<SourceLocation> findDirective(const syntax::SyntaxNode& root) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::LineComment &&
                trivia.kind != parsing::TriviaKind::BlockComment) {
                continue;
            }

            std::string lowered(trivia.getRawText());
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
            if (!matchesDirective(directive))
                continue;

            auto base = trivia.getExplicitLocation().value_or(it->location());
            return SourceLocation(base.buffer(), base.offset() + start);
        }
    }

    return std::nullopt;
}

} // namespace starc021315b_reset_and_register_semantics

using namespace starc021315b_reset_and_register_semantics;

class STARC021315bResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021315bResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findDirective(tree->root())) {
                diagnostics.add(diag::STARC021315bResetAndRegisterSemantics, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021315bResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use Design Compiler asynchronous set and reset directives";
    }
    std::string name() const override { return "STARC021315bResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use Design Compiler asynchronous set and reset directives";
    }
};

REGISTER(STARC021315bResetAndRegisterSemantics, STARC021315bResetAndRegisterSemantics, TidyKind::Synthesis)
