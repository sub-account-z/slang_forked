// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace multiple_files_cell_define {

static std::optional<SourceLocation> findMultiModuleCellDefine(const syntax::SyntaxNode& root) {
    bool inCellDefine = false;
    int moduleCount = 0;

    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (!syntax)
                continue;

            if (syntax->kind == syntax::SyntaxKind::CellDefineDirective) {
                inCellDefine = true;
                moduleCount = 0;
            }
            else if (syntax->kind == syntax::SyntaxKind::EndCellDefineDirective) {
                inCellDefine = false;
                moduleCount = 0;
            }
        }

        if (!inCellDefine)
            continue;

        if (it->kind == parsing::TokenKind::ModuleKeyword) {
            moduleCount++;
            if (moduleCount >= 2)
                return it->location();
        }
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace multiple_files_cell_define

using namespace multiple_files_cell_define;

class MultipleFilesCellDefine : public TidyCheck {
public:
    [[maybe_unused]] explicit MultipleFilesCellDefine(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findMultiModuleCellDefine(tree->root()))
                diagnostics.add(diag::MultipleFilesCellDefine, *location);
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::MultipleFilesCellDefine; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Scope of `celldefine spans across multiple files. Note: This Tag will be deprecated in a future r...";
    }
    std::string name() const override { return "MultipleFilesCellDefine"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Scope of `celldefine spans across multiple files. Note: This Tag will be deprecated in a future r...";
    }
};

REGISTER(MultipleFilesCellDefine, MultipleFilesCellDefine, TidyKind::Synthesis)
