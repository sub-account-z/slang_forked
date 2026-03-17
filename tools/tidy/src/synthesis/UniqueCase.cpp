// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/text/SourceManager.h"

#include <cctype>
#include <algorithm>
#include <optional>
#include <regex>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace unique_case {

static bool containsLegacyCasePragma(std::string_view text) {
    auto containsInsensitive = [&](std::string_view needle) {
        return std::search(text.begin(), text.end(), needle.begin(), needle.end(),
                           [](char lhs, char rhs) {
                               return std::tolower((unsigned char)lhs) ==
                                      std::tolower((unsigned char)rhs);
                           }) != text.end();
    };

    return containsInsensitive("full_case") || containsInsensitive("parallel_case");
}

static std::string_view getSourceText(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return {};

    return buffer.substr(startOffset, endOffset - startOffset);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    const syntax::SyntaxNode& syntaxRoot;

    MainVisitor(Diagnostics& diagnostics, const syntax::SyntaxNode& syntaxRoot) :
        TidyVisitor(diagnostics), syntaxRoot(syntaxRoot) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.check == UniquePriorityCheck::None)
            return;

        auto sourceManager = Registry::getSourceManager();
        if (sourceManager && containsLegacyCasePragma(getSourceText(*sourceManager, stmt.sourceRange))) {
            diags.add(diag::UniqueCase, stmt.sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace unique_case

using namespace unique_case;

class UniqueCase : public TidyCheck {
public:
    [[maybe_unused]] explicit UniqueCase(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            MainVisitor visitor(diagnostics, tree->root());
            root.visit(visitor);
        }

        if (!diagnostics.empty())
            return false;

        if (auto sm = root.getCompilation().getSourceManager()) {
            std::smatch match;
            static const std::regex legacyCase(
                R"((unique|unique0|priority)\s+case[\s\S]*?(full_case|parallel_case))",
                std::regex::icase);
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                auto range = tree->root().sourceRange();
                if (!range.start().valid() || range.start().buffer() != range.end().buffer())
                    continue;

                auto buffer = range.start().buffer();
                auto text = std::string(sm->getSourceText(buffer));
                if (std::regex_search(text, match, legacyCase)) {
                    diagnostics.add(diag::UniqueCase, SourceLocation(buffer, size_t(match.position())));
                    break;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::UniqueCase; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Unique, Unique0, or priority case constructs used with full_case or parallel_case or both";
    }
    std::string name() const override { return "UniqueCase"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Unique, Unique0, or priority case constructs used with full_case or parallel_case or both";
    }
};

REGISTER(UniqueCase, UniqueCase, TidyKind::Synthesis)
