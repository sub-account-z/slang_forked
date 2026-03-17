// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace directive_check {

void collectDirectiveLocations(const syntax::SyntaxNode& root,
                               std::vector<SourceLocation>& locations) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax)
                continue;

            switch (syntax->kind) {
                case syntax::SyntaxKind::IfDefDirective:
                case syntax::SyntaxKind::IfNDefDirective:
                    locations.push_back(
                        syntax->as<syntax::ConditionalBranchDirectiveSyntax>().directive.location());
                    break;
                case syntax::SyntaxKind::UndefDirective:
                    locations.push_back(syntax->as<syntax::UndefDirectiveSyntax>().directive.location());
                    break;
                case syntax::SyntaxKind::IncludeDirective:
                    locations.push_back(
                        syntax->as<syntax::IncludeDirectiveSyntax>().directive.location());
                    break;
                default:
                    break;
            }
        }
    }
}

} // namespace directive_check

using namespace directive_check;

class DirectiveCheck : public TidyCheck {
public:
    [[maybe_unused]] explicit DirectiveCheck(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            std::vector<SourceLocation> locations;
            directive_check::collectDirectiveLocations(tree->root(), locations);
            for (auto location : locations)
                diagnostics.add(diag::DirectiveCheck, location);
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DirectiveCheck; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Dumps information about ifdef , undef , and include directives used in design";
    }
    std::string name() const override { return "DirectiveCheck"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Dumps information about ifdef , undef , and include directives used in design";
    }
};

REGISTER(DirectiveCheck, DirectiveCheck, TidyKind::Synthesis)
