// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

#include <optional>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w143_structural_guideline {
static std::optional<SourceLocation> findDuplicateMacroDefinition(const syntax::SyntaxNode& root) {
    std::unordered_set<std::string> seen;
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax || syntax->kind != syntax::SyntaxKind::DefineDirective)
                continue;

            auto& define = syntax->as<syntax::DefineDirectiveSyntax>();
            auto macroName = std::string(define.name.valueText());
            if (!seen.insert(macroName).second)
                return define.name.location();
        }
    }

    return std::nullopt;
}
} // namespace lint_w143_structural_guideline

using namespace lint_w143_structural_guideline;

class LintW143StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW143StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto dupLocation = findDuplicateMacroDefinition(tree->root())) {
                diagnostics.add(diag::LintW143StructuralGuideline, *dupLocation);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW143StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Macro has been redefined";
    }
    std::string name() const override { return "LintW143StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Macro has been redefined";
    }
};

REGISTER(LintW143StructuralGuideline, LintW143StructuralGuideline, TidyKind::Style)
