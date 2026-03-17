// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include <string>
#include "slang/syntax/SyntaxPrinter.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w34_structural_guideline {

static bool isUserDefinedMacroInTree(const syntax::SyntaxTree& tree,
                                     const syntax::DefineDirectiveSyntax& macro) {
    if (macro.name.valueText().starts_with("__"))
        return false;

    auto originalLoc = tree.sourceManager().getFullyOriginalLoc(macro.name.location());
    auto buffer = originalLoc.buffer();
    if (!buffer.valid())
        return false;

    for (auto sourceBuffer : tree.getSourceBufferIds()) {
        if (sourceBuffer == buffer)
            return true;
    }

    return false;
}

static bool isMacroUsed(const syntax::SyntaxTree& tree, std::string_view name) {
    for (auto it = tree.root().tokens_begin(); it != tree.root().tokens_end(); ++it) {
        auto macroName = tree.sourceManager().getMacroName(it->location());
        if (macroName == name)
            return true;
    }

    auto printed = syntax::SyntaxPrinter(tree.sourceManager())
                       .setIncludeDirectives(true)
                       .setExpandIncludes(false)
                       .setExpandMacros(false)
                       .setSquashNewlines(false)
                       .print(tree)
                       .str();

    return printed.find("`" + std::string(name)) != std::string::npos;
}

} // namespace lint_w34_structural_guideline

using namespace lint_w34_structural_guideline;

class LintW34StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW34StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            for (auto macro : tree->getDefinedMacros()) {
                if (!isUserDefinedMacroInTree(*tree, *macro))
                    continue;

                if (!isMacroUsed(*tree, macro->name.valueText()))
                    diagnostics.add(diag::LintW34StructuralGuideline, macro->name.location());
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW34StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Macro defined but never used";
    }
    std::string name() const override { return "LintW34StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Macro defined but never used";
    }
};

REGISTER(LintW34StructuralGuideline, LintW34StructuralGuideline, TidyKind::Style)
