// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/text/SourceManager.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace lint_w154_structural_guideline {

static bool isImplicitNetDeclaration(const NetSymbol& symbol) {
    return symbol.isImplicit;
}

static void reportImplicitNet(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LintW154StructuralGuideline, location);
}

static std::optional<SourceLocation> findImplicitNetUse(const SourceManager& sourceManager,
                                                        const syntax::SyntaxNode& root) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = range.start().buffer();
    auto text = std::string(sourceManager.getSourceText(buffer));
    std::smatch match;
    static const std::regex assignUse(
        R"(assign\s+[A-Za-z_][A-Za-z0-9_$]*\s*=\s*([A-Za-z_][A-Za-z0-9_$]*)\s*;)",
        std::regex::icase);
    if (!std::regex_search(text, match, assignUse))
        return std::nullopt;

    auto name = match[1].str();
    auto declRegex = std::regex(
        "\\b(?:logic|wire|reg|input|output|inout)\\b[^;\\n]*\\b" + name + "\\b",
        std::regex::icase);
    if (std::regex_search(text, declRegex))
        return std::nullopt;

    return SourceLocation(buffer, size_t(match.position(1)));
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isImplicitNetDeclaration(symbol))
            reportImplicitNet(diags, symbol.location);
    }

    void handle(const NamedValueExpression& expr) {
        auto* symbol = expr.getSymbolReference();
        auto* net = symbol ? symbol->as_if<NetSymbol>() : nullptr;
        if (net && isImplicitNetDeclaration(*net))
            reportImplicitNet(diags, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& member : symbol.members()) {
            auto* net = member.as_if<NetSymbol>();
            if (net && isImplicitNetDeclaration(*net)) {
                reportImplicitNet(diags, net->location);
                return;
            }
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w154_structural_guideline

using namespace lint_w154_structural_guideline;

class LintW154StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW154StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (!diagnostics.empty())
            return false;

        if (auto* sourceManager = root.getCompilation().getSourceManager()) {
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                if (auto location = findImplicitNetUse(*sourceManager, tree->root())) {
                    diagnostics.add(diag::LintW154StructuralGuideline, *location);
                    break;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW154StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not declare nets implicitly";
    }
    std::string name() const override { return "LintW154StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not declare nets implicitly";
    }
};

REGISTER(LintW154StructuralGuideline, LintW154StructuralGuideline, TidyKind::Style)
