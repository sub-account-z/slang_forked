// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/AllSyntax.h"

#include "slang/text/SourceManager.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace scoped_variable_used_before_define {

static std::optional<SourceLocation> findScopedUseBeforeDefine(const SourceManager& sourceManager,
                                                               const syntax::SyntaxNode& root) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = range.start().buffer();
    auto text = std::string(sourceManager.getSourceText(buffer));
    static const std::regex scopedUseRegex(
        R"(\b([A-Za-z_][A-Za-z0-9_$]*)\s*\.\s*[A-Za-z_][A-Za-z0-9_$]*)");

    for (std::sregex_iterator it(text.begin(), text.end(), scopedUseRegex), end; it != end; ++it) {
        auto base = (*it)[1].str();
        auto useOffset = static_cast<size_t>((*it).position(1));

        std::regex declRegex("\\b[A-Za-z_][A-Za-z0-9_$]*\\s+" + base + "\\s*(?:;|\\()");
        std::smatch declMatch;
        auto prefix = text.substr(0, useOffset);
        auto suffix = text.substr(useOffset);
        if (!std::regex_search(prefix, declMatch, declRegex) &&
            std::regex_search(suffix, declMatch, declRegex)) {
            return SourceLocation(buffer, useOffset);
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

} // namespace scoped_variable_used_before_define

using namespace scoped_variable_used_before_define;

class ScopedVariableUsedBeforeDefine : public TidyCheck {
public:
    [[maybe_unused]] explicit ScopedVariableUsedBeforeDefine(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findScopedUseBeforeDefine(sourceManager, tree->root())) {
                diagnostics.add(diag::ScopedVariableUsedBeforeDefine, *location);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ScopedVariableUsedBeforeDefine; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports scoped variables that are used before defining";
    }
    std::string name() const override { return "ScopedVariableUsedBeforeDefine"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports scoped variables that are used before defining";
    }
};

REGISTER(ScopedVariableUsedBeforeDefine, ScopedVariableUsedBeforeDefine, TidyKind::Synthesis)
