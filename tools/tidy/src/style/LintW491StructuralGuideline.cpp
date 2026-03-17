// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include "slang/text/SourceManager.h"

#include <cctype>
#include <charconv>

using namespace slang;

namespace lint_w491_structural_guideline {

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

static bool willQuestionExtend(std::string_view text) {
    auto apos = text.find('\'');
    if (apos == std::string_view::npos)
        return false;

    auto width = parseWidth(text.substr(0, apos));
    if (!width)
        return false;

    auto rest = text.substr(apos + 1);
    if (!rest.empty() && (rest.front() == 's' || rest.front() == 'S'))
        rest.remove_prefix(1);
    if (rest.empty())
        return false;

    char base = static_cast<char>(std::tolower(static_cast<unsigned char>(rest.front())));
    rest.remove_prefix(1);
    while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.front())))
        rest.remove_prefix(1);

    std::string digits;
    for (char ch : rest) {
        if (ch != '_')
            digits.push_back(ch);
    }

    if (digits.empty() || digits.front() != '?')
        return false;

    int bitsPerDigit = 0;
    switch (base) {
        case 'b': bitsPerDigit = 1; break;
        case 'o': bitsPerDigit = 3; break;
        case 'h': bitsPerDigit = 4; break;
        default: return false;
    }

    return *width > int(digits.size()) * bitsPerDigit;
}

static std::optional<SourceLocation> findQuestionExtension(const SourceManager& sourceManager,
                                                           const syntax::SyntaxNode& root) {
    using namespace slang::syntax;

    struct SyntaxCheckVisitor : SyntaxVisitor<SyntaxCheckVisitor> {
        const SourceManager& sourceManager;
        std::optional<SourceLocation> location;

        explicit SyntaxCheckVisitor(const SourceManager& sourceManager) : sourceManager(sourceManager) {}

        void handle(const CaseStatementSyntax& syntax) {
            if (location)
                return;

            for (auto item : syntax.items) {
                if (item->kind != SyntaxKind::StandardCaseItem)
                    continue;

                auto& standardItem = item->as<StandardCaseItemSyntax>();
                for (auto expr : standardItem.expressions) {
                    if (expr->kind != SyntaxKind::IntegerVectorExpression)
                        continue;

                    if (willQuestionExtend(getNodeText(sourceManager, *expr))) {
                        location = expr->sourceRange().start();
                        return;
                    }
                }
            }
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

} // namespace lint_w491_structural_guideline

using namespace lint_w491_structural_guideline;

class LintW491StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW491StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findQuestionExtension(sourceManager, tree->root())) {
                diagnostics.add(diag::LintW491StructuralGuideline, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW491StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Constant will be ?-extended"; }
    std::string name() const override { return "LintW491StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Constant will be ?-extended"; }
};

REGISTER(LintW491StructuralGuideline, LintW491StructuralGuideline, TidyKind::Style)
