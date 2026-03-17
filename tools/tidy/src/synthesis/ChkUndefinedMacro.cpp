// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace chk_undefined_macro {

static std::optional<SourceLocation> findUndefinedMacro(const syntax::SyntaxNode& root) {
    std::unordered_set<std::string> defined;
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax)
                continue;

            if (syntax->kind == syntax::SyntaxKind::DefineDirective) {
                defined.emplace(std::string(syntax->as<syntax::DefineDirectiveSyntax>().name.valueText()));
            }
            else if (syntax->kind == syntax::SyntaxKind::UndefDirective) {
                auto& undef = syntax->as<syntax::UndefDirectiveSyntax>();
                auto name = std::string(undef.name.valueText());
                if (!defined.contains(name))
                    return undef.directive.location();

                defined.erase(name);
            }
        }
    }

    return std::nullopt;
}

} // namespace chk_undefined_macro

using namespace chk_undefined_macro;

class ChkUndefinedMacro : public TidyCheck {
public:
    [[maybe_unused]] explicit ChkUndefinedMacro(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUndefinedMacro(tree->root()))
                diagnostics.add(diag::ChkUndefinedMacro, *location);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ChkUndefinedMacro; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Macro is not defined before undefining it";
    }
    std::string name() const override { return "ChkUndefinedMacro"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Macro is not defined before undefining it";
    }
};

REGISTER(ChkUndefinedMacro, ChkUndefinedMacro, TidyKind::Synthesis)
