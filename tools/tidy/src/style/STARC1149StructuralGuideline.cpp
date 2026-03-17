// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <charconv>

using namespace slang;
using namespace slang::ast;

namespace starc1149_structural_guideline {
static std::optional<int> parseWidth(std::string_view text) {
    int width = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), width);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size())
        return std::nullopt;
    return width;
}

static std::optional<SourceLocation> findLargeUntypedParameter(const syntax::SyntaxNode& root) {
    struct ParameterVisitor : public syntax::SyntaxVisitor<ParameterVisitor> {
        std::optional<SourceLocation> location;

        void handle(const syntax::ParameterDeclarationSyntax& syntax) {
            if (location || syntax.type->kind != syntax::SyntaxKind::ImplicitType)
                return;

            for (auto declarator : syntax.declarators) {
                if (!declarator->initializer)
                    continue;

                auto& expr = *declarator->initializer->expr;
                if (expr.kind != syntax::SyntaxKind::IntegerVectorExpression)
                    continue;

                auto& literal = expr.as<syntax::IntegerVectorExpressionSyntax>();
                auto width = parseWidth(literal.size.rawText());
                if (width && *width > 32) {
                    location = declarator->name.location();
                    return;
                }
            }
        }
    };

    ParameterVisitor visitor;
    root.visit(visitor);
    return visitor.location;
}

} // namespace starc1149_structural_guideline

using namespace starc1149_structural_guideline;

class STARC1149StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC1149StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findLargeUntypedParameter(tree->root())) {
                diagnostics.add(diag::STARC1149StructuralGuideline, *location);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC1149StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Parameters wider than 32 bits must declare an explicit bit width";
    }
    std::string name() const override { return "STARC1149StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects implicit-type parameters initialized with literals wider than 32 bits";
    }
};

REGISTER(STARC1149StructuralGuideline, STARC1149StructuralGuideline, TidyKind::Style)
