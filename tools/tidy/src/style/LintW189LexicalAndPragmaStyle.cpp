// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w189_lexical_and_pragma_style {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* syntaxNode = symbol.getDefinition().getSyntax();
        if (!syntaxNode)
            return;

        // Scan all trivia for nested translate_off (two translate_off without translate_on)
        bool inTranslateOff = false;
        for (auto it = syntaxNode->tokens_begin(); it != syntaxNode->tokens_end(); ++it) {
            for (auto& trivia : it->trivia()) {
                auto text = trivia.getRawText();
                if (text.find("translate_off") != std::string_view::npos) {
                    if (inTranslateOff) {
                        // Nested translate_off detected
                        diags.add(diag::LintW189LexicalAndPragmaStyle, symbol.location);
                        return;
                    }
                    inTranslateOff = true;
                }
                else if (text.find("translate_on") != std::string_view::npos) {
                    inTranslateOff = false;
                }
            }
        }
    }
};

} // namespace lint_w189_lexical_and_pragma_style

using namespace lint_w189_lexical_and_pragma_style;

class LintW189LexicalAndPragmaStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW189LexicalAndPragmaStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW189LexicalAndPragmaStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Nested Synopsys translate_off comments";
    }
    std::string name() const override { return "LintW189LexicalAndPragmaStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Nested Synopsys translate_off comments";
    }
};

REGISTER(LintW189LexicalAndPragmaStyle, LintW189LexicalAndPragmaStyle, TidyKind::Style)
