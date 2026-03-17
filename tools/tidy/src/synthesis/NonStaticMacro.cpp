// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/parsing/TokenKind.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace non_static_macro {

static bool isNonStaticMacro(const syntax::DefineDirectiveSyntax& macro) {
    if (macro.formalArguments)
        return true;

    for (auto token : macro.body) {
        switch (token.kind) {
            case parsing::TokenKind::Identifier:
            case parsing::TokenKind::SystemIdentifier:
                return true;
            default:
                break;
        }
    }

    return false;
}

} // namespace non_static_macro

using namespace non_static_macro;

class NonStaticMacro : public TidyCheck {
public:
    [[maybe_unused]] explicit NonStaticMacro(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            for (auto macro : tree->getDefinedMacros()) {
                if (isNonStaticMacro(*macro))
                    diagnostics.add(diag::NonStaticMacro, macro->name.location());
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NonStaticMacro; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Macro evaluates to non-static value";
    }
    std::string name() const override { return "NonStaticMacro"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Macro evaluates to non-static value";
    }
};

REGISTER(NonStaticMacro, NonStaticMacro, TidyKind::Synthesis)
