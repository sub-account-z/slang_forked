// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"
#include "slang/text/SourceManager.h"

#include <optional>
#include <regex>

using namespace slang;
using namespace slang::ast;

namespace lint_w484_structural_guideline {

using namespace slang::syntax;

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct AddSubRhsVisitor : SyntaxVisitor<AddSubRhsVisitor> {
    bool found = false;

    void handle(const BinaryExpressionSyntax& syntax) {
        auto text = syntax.operatorToken.rawText();
        if (text == "+" || text == "-") {
            found = true;
            return;
        }

        visitDefault(syntax);
    }

    void visitDefault(const SyntaxNode& node) {
        if (!found)
            SyntaxVisitor<AddSubRhsVisitor>::visitDefault(node);
    }
};

struct AssignmentSyntaxVisitor : SyntaxVisitor<AssignmentSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const BinaryExpressionSyntax& syntax) {
        if (!location && isAssignmentSyntaxKind(syntax.kind)) {
            AddSubRhsVisitor rhsVisitor;
            syntax.right->visit(rhsVisitor);
            if (rhsVisitor.found) {
                location = syntax.operatorToken.location();
                return;
            }
        }

        visitDefault(syntax);
    }

    void visitDefault(const SyntaxNode& node) {
        if (!location)
            SyntaxVisitor<AssignmentSyntaxVisitor>::visitDefault(node);
    }
};

static std::optional<SourceLocation> findAddSubAssignmentText(const syntax::SyntaxNode& syntax,
                                                              const SourceManager& sourceManager) {
    auto range = syntax.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return std::nullopt;

    auto text = std::string(buffer.substr(startOffset, endOffset - startOffset));
    static const std::regex addSubAssign(
        R"((?:^|\n)\s*(?:assign\s+)?[A-Za-z_][A-Za-z0-9_$\[\]]*\s*=\s*[^;\n]*[+\-][^;\n]*;)",
        std::regex::icase);
    std::smatch match;
    if (!std::regex_search(text, match, addSubAssign))
        return std::nullopt;

    return SourceLocation(range.start().buffer(), startOffset + size_t(match.position()));
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (expr.right().kind != ExpressionKind::BinaryOp)
            return;

        auto& binary = expr.right().as<BinaryExpression>();
        if (binary.op != BinaryOperator::Add && binary.op != BinaryOperator::Subtract)
            return;

        if (expr.left().type->getBitWidth() <= expr.right().type->getBitWidth())
            diags.add(diag::LintW484StructuralGuideline, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w484_structural_guideline

using namespace lint_w484_structural_guideline;

class LintW484StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW484StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (!diagnostics.empty())
            return false;

        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            AssignmentSyntaxVisitor syntaxVisitor;
            tree->root().visit(syntaxVisitor);
            if (syntaxVisitor.location) {
                diagnostics.add(diag::LintW484StructuralGuideline, *syntaxVisitor.location);
                break;
            }

            if (auto* sourceManager = root.getCompilation().getSourceManager()) {
                if (auto location = findAddSubAssignmentText(tree->root(), *sourceManager)) {
                    diagnostics.add(diag::LintW484StructuralGuideline, *location);
                    break;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW484StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Possible loss of carry or borrow due to addition or subtraction";
    }
    std::string name() const override { return "LintW484StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Possible loss of carry or borrow due to addition or subtraction";
    }
};

REGISTER(LintW484StructuralGuideline, LintW484StructuralGuideline, TidyKind::Style)
