// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace diff_timescale_used {

static std::string canonicalTimescale(const syntax::TimeScaleDirectiveSyntax& syntax) {
    return std::string(syntax.timeUnit.rawText()) + "/" + std::string(syntax.timePrecision.rawText());
}

static void collectTimescales(const syntax::SyntaxNode& root,
                              std::vector<std::pair<std::string, SourceLocation>>& timescales) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax || syntax->kind != syntax::SyntaxKind::TimeScaleDirective)
                continue;

            auto& directive = syntax->as<syntax::TimeScaleDirectiveSyntax>();
            timescales.emplace_back(canonicalTimescale(directive), directive.directive.location());
        }
    }
}

} // namespace diff_timescale_used

using namespace diff_timescale_used;

class DiffTimescaleUsed : public TidyCheck {
public:
    [[maybe_unused]] explicit DiffTimescaleUsed(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        std::optional<std::string> baseline;
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            std::vector<std::pair<std::string, SourceLocation>> timescales;
            collectTimescales(tree->root(), timescales);
            for (auto& [value, location] : timescales) {
                if (!baseline) {
                    baseline = value;
                    continue;
                }

                if (*baseline != value)
                    diagnostics.add(diag::DiffTimescaleUsed, location);
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DiffTimescaleUsed; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Design should not have different timescales for different modules";
    }
    std::string name() const override { return "DiffTimescaleUsed"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Design should not have different timescales for different modules";
    }
};

REGISTER(DiffTimescaleUsed, DiffTimescaleUsed, TidyKind::Style)
