// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <cctype>
#include <optional>

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;

namespace lint_w121_naming_convention {
static bool hasDisallowedName(std::string_view name) {
    if (name.empty() || !std::isupper(static_cast<unsigned char>(name.front())))
        return false;

    for (char ch : name) {
        if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_')
            return false;
    }

    return true;
}

struct MainVisitor : syntax::SyntaxVisitor<MainVisitor> {
    Diagnostics& diagnostics;

    explicit MainVisitor(Diagnostics& diagnostics) : diagnostics(diagnostics) {}

    void handle(const syntax::FunctionDeclarationSyntax& syntax) {
        auto name = syntax.prototype->name->getFirstToken();
        if (hasDisallowedName(name.valueText()))
            diagnostics.add(diag::LintW121NamingConvention, name.location());
    }

    void handle(const syntax::BlockStatementSyntax& syntax) {
        if (syntax.blockName && hasDisallowedName(syntax.blockName->name.valueText()))
            diagnostics.add(diag::LintW121NamingConvention, syntax.blockName->name.location());
    }

    template<typename T>
    void visitDefault(const T& node) {
        syntax::SyntaxVisitor<MainVisitor>::visitDefault(node);
    }
};

static void checkDefineDirectives(const syntax::SyntaxNode& root, Diagnostics& diagnostics) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax || syntax->kind != syntax::SyntaxKind::DefineDirective)
                continue;

            auto& define = syntax->as<syntax::DefineDirectiveSyntax>();
            if (hasDisallowedName(define.name.valueText()))
                diagnostics.add(diag::LintW121NamingConvention, define.name.location());
        }
    }
}

} // namespace lint_w121_naming_convention

using namespace lint_w121_naming_convention;

class LintW121NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW121NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);

        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            tree->root().visit(visitor);
            checkDefineDirectives(tree->root(), diagnostics);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW121NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A variable name collides with and may shadow another variable";
    }
    std::string name() const override { return "LintW121NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A variable name collides with and may shadow another variable";
    }
};

REGISTER(LintW121NamingConvention, LintW121NamingConvention, TidyKind::Style)
