// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <charconv>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w163_structural_guideline {

static std::optional<int> parseWidth(std::string_view text) {
    int width = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), width);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size())
        return std::nullopt;
    return width;
}

static std::string_view getNodeText(const SourceManager& sourceManager,
                                    const syntax::SyntaxNode& node) {
    auto range = node.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto source = sourceManager.getSourceText(range.start().buffer());
    auto start = range.start().offset();
    auto end = range.end().offset();
    if (end <= start || end > source.size())
        return {};

    return source.substr(start, end - start);
}

static std::optional<int> parsePackedWidth(std::string_view text) {
    auto open = text.find('[');
    auto colon = text.find(':', open == std::string_view::npos ? 0 : open + 1);
    auto close = text.find(']', colon == std::string_view::npos ? 0 : colon + 1);
    if (open == std::string_view::npos || colon == std::string_view::npos || close == std::string_view::npos)
        return std::nullopt;

    auto left = parseWidth(text.substr(open + 1, colon - open - 1));
    auto right = parseWidth(text.substr(colon + 1, close - colon - 1));
    if (!left || !right)
        return std::nullopt;

    return *left > *right ? *left - *right + 1 : *right - *left + 1;
}

static bool isAssignmentSyntaxKind(slang::syntax::SyntaxKind kind) {
    using namespace slang::syntax;
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

static std::optional<SourceLocation> findTruncatingLiteralAssign(const SourceManager& sourceManager,
                                                                 const syntax::SyntaxNode& root) {
    using namespace slang::syntax;

    struct SyntaxCheckVisitor : SyntaxVisitor<SyntaxCheckVisitor> {
        const SourceManager& sourceManager;
        std::unordered_map<std::string, int> widths;
        std::optional<SourceLocation> location;

        explicit SyntaxCheckVisitor(const SourceManager& sourceManager) : sourceManager(sourceManager) {}

        void handle(const DataDeclarationSyntax& syntax) {
            auto width = parsePackedWidth(getNodeText(sourceManager, *syntax.type));
            if (!width)
                return;

            for (auto declarator : syntax.declarators)
                widths.emplace(std::string(declarator->name.valueText()), *width);
        }

        void handle(const BinaryExpressionSyntax& syntax) {
            if (location || !isAssignmentSyntaxKind(syntax.kind) ||
                syntax.left->kind != SyntaxKind::IdentifierName ||
                syntax.right->kind != SyntaxKind::IntegerVectorExpression) {
                visitDefault(syntax);
                return;
            }

            auto name = syntax.left->as<IdentifierNameSyntax>().identifier.valueText();
            auto it = widths.find(std::string(name));
            if (it == widths.end())
                return;

            auto literalWidth = parseWidth(syntax.right->as<IntegerVectorExpressionSyntax>().size.rawText());
            if (literalWidth && *literalWidth > it->second)
                location = syntax.sourceRange().start();
        }

        void visitDefault(const SyntaxNode& node) {
            if (!location)
                SyntaxVisitor<SyntaxCheckVisitor>::visitDefault(node);
        }
    };

    SyntaxCheckVisitor visitor(sourceManager);
    root.visit(visitor);
    return visitor.location;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (!IntegerLiteral::isKind(expr.right().kind))
            return;

        auto lhsWidth = expr.left().type->getBitWidth();
        auto* syntax = expr.right().syntax;
        if (!syntax || syntax->kind != slang::syntax::SyntaxKind::IntegerVectorExpression)
            return;

        auto& literal = syntax->as<slang::syntax::IntegerVectorExpressionSyntax>();
        auto rhsWidth = parseWidth(literal.size.rawText());
        if (lhsWidth > 0 && rhsWidth && *rhsWidth > lhsWidth)
            diags.add(diag::LintW163StructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};} // namespace lint_w163_structural_guideline

using namespace lint_w163_structural_guideline;

class LintW163StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW163StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findTruncatingLiteralAssign(sourceManager, tree->root())) {
                diagnostics.add(diag::LintW163StructuralGuideline, *location);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW163StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Truncation of bits in constant integer conversion";
    }
    std::string name() const override { return "LintW163StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Truncation of bits in constant integer conversion";
    }
};

REGISTER(LintW163StructuralGuideline, LintW163StructuralGuideline, TidyKind::Style)
