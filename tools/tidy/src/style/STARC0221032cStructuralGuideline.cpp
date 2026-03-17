// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <charconv>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace starc0221032c_structural_guideline {

static std::optional<int> parseWidth(std::string_view text) {
    int width = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), width);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size())
        return std::nullopt;
    return width;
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

static bool isArithmeticOperator(std::string_view op) {
    return op == "+" || op == "-" || op == "*" || op == "/" || op == "%" || op == "&" ||
           op == "|" || op == "^" || op == "^~" || op == "~^";
}

static std::optional<SourceLocation> findUnequalArithmeticWidth(const SourceManager& sourceManager,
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
            if (location || syntax.left->kind != SyntaxKind::IdentifierName ||
                syntax.right->kind != SyntaxKind::IdentifierName ||
                !isArithmeticOperator(syntax.operatorToken.rawText())) {
                visitDefault(syntax);
                return;
            }

            auto lhsIt = widths.find(std::string(syntax.left->as<IdentifierNameSyntax>().identifier.valueText()));
            auto rhsIt = widths.find(std::string(syntax.right->as<IdentifierNameSyntax>().identifier.valueText()));
            if (lhsIt != widths.end() && rhsIt != widths.end() && lhsIt->second != rhsIt->second)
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

    void handle(const BinaryExpression& expr) {
        switch (expr.op) {
            case BinaryOperator::Add:
            case BinaryOperator::Subtract:
            case BinaryOperator::Multiply:
            case BinaryOperator::Divide:
            case BinaryOperator::Mod:
            case BinaryOperator::BinaryAnd:
            case BinaryOperator::BinaryOr:
            case BinaryOperator::BinaryXor:
            case BinaryOperator::BinaryXnor:
                break;
            default:
                return;
        }

        if (expr.left().type->getBitWidth() != expr.right().type->getBitWidth())
            diags.add(diag::STARC0221032cStructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0221032c_structural_guideline

using namespace starc0221032c_structural_guideline;

class STARC0221032cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0221032cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUnequalArithmeticWidth(sourceManager, tree->root())) {
                diagnostics.add(diag::STARC0221032cStructuralGuideline, *location);
                break;
            }
        }

        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0221032cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Unequal length operands in bit/arithmetic operator (Verilog)";
    }
    std::string name() const override { return "STARC0221032cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Unequal length operands in bit/arithmetic operator (Verilog)";
    }
};

REGISTER(STARC0221032cStructuralGuideline, STARC0221032cStructuralGuideline, TidyKind::Style)
