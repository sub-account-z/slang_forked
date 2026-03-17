// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/text/SourceManager.h"

using namespace slang;
using namespace slang::ast;

namespace chk_carriage_return {

static bool hasEmptyLastLine(std::string_view text) {
    while (!text.empty() && text.back() == '\0')
        text.remove_suffix(1);

    if (text.size() >= 4 && text.substr(text.size() - 4) == "\r\n\r\n")
        return true;

    if (text.size() >= 2) {
        auto suffix = text.substr(text.size() - 2);
        if (suffix == "\n\n" || suffix == "\r\r")
            return true;
    }

    return false;
}

static std::optional<SourceLocation> findMissingTrailingNewline(const syntax::SyntaxNode& root,
                                                                const SourceManager& sourceManager) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto bufferId = range.start().buffer();
    auto text = sourceManager.getSourceText(bufferId);
    while (!text.empty() && text.back() == '\0')
        text.remove_suffix(1);

    if (text.empty())
        return std::nullopt;

    if (hasEmptyLastLine(text))
        return std::nullopt;

    return SourceLocation(bufferId, text.size() - 1);
}

struct MainVisitor {
    explicit MainVisitor(Diagnostics& diagnostics) : diagnostics(diagnostics) {}

    void checkTree(const syntax::SyntaxNode& root, const SourceManager& sourceManager) {
        if (auto location = findMissingTrailingNewline(root, sourceManager))
            diagnostics.add(diag::ChkCarriageReturn, *location);
    }

    Diagnostics& diagnostics;
};

} // namespace chk_carriage_return

using namespace chk_carriage_return;

class ChkCarriageReturn : public TidyCheck {
public:
    [[maybe_unused]] explicit ChkCarriageReturn(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto* sourceManager = root.getCompilation().getSourceManager();
        if (!sourceManager)
            return true;

        MainVisitor visitor(diagnostics);
        for (auto& tree : root.getCompilation().getSyntaxTrees())
            visitor.checkTree(tree->root(), *sourceManager);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ChkCarriageReturn; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Carriage return should be last line of a file";
    }
    std::string name() const override { return "ChkCarriageReturn"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Carriage return should be last line of a file";
    }
};

REGISTER(ChkCarriageReturn, ChkCarriageReturn, TidyKind::Style)
