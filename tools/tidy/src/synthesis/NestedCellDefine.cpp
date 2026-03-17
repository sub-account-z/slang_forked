// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace nested_cell_define {

std::optional<SourceLocation> findViolation(const syntax::SyntaxNode& root) {
    std::optional<SourceLocation> violation;
    int depth = 0;

    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax)
                continue;

            if (syntax->kind == syntax::SyntaxKind::CellDefineDirective) {
                auto location = syntax->as<syntax::SimpleDirectiveSyntax>().directive.location();
                if (depth > 0 && !violation)
                    violation = location;
                depth++;
            }
            else if (syntax->kind == syntax::SyntaxKind::EndCellDefineDirective) {
                if (depth > 0)
                    depth--;
            }
        }
    }

    return violation;
}

} // namespace nested_cell_define

using namespace nested_cell_define;

class NestedCellDefine : public TidyCheck {
public:
    [[maybe_unused]] explicit NestedCellDefine(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto violation = nested_cell_define::findViolation(tree->root()))
                diagnostics.add(diag::NestedCellDefine, *violation);
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NestedCellDefine; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "There is a `celldefine in the source before a `endcelldefine to close the previous `celldefine";
    }
    std::string name() const override { return "NestedCellDefine"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "There is a `celldefine in the source before a `endcelldefine to close the previous `celldefine";
    }
};

REGISTER(NestedCellDefine, NestedCellDefine, TidyKind::Synthesis)
