// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace expression_paren {

static bool isArithmeticOp(BinaryOperator op) {
    switch (op) {
        case BinaryOperator::Add:
        case BinaryOperator::Subtract:
        case BinaryOperator::Multiply:
        case BinaryOperator::Divide:
        case BinaryOperator::Mod:
            return true;
        default:
            return false;
    }
}

static bool hasNestedArithmetic(const Expression& expr) {
    const Expression& unwrapped = expr.unwrapImplicitConversions();
    auto* binary = unwrapped.as_if<BinaryExpression>();
    if (!binary || !isArithmeticOp(binary->op))
        return false;

    auto childHasArithmetic = [](const Expression& operand) {
        const Expression& child = operand.unwrapImplicitConversions();
        auto* childBinary = child.as_if<BinaryExpression>();
        return childBinary && isArithmeticOp(childBinary->op);
    };

    return childHasArithmetic(binary->left()) || childHasArithmetic(binary->right());
}

static bool isParenthesized(const Expression& expr) {
    return expr.syntax && expr.syntax->kind == syntax::SyntaxKind::ParenthesizedExpression;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        const Expression& rhs = expr.right().unwrapImplicitConversions();
        if (!isParenthesized(rhs) && hasNestedArithmetic(rhs))
            diags.add(diag::ExpressionParen, rhs.sourceRange.start());
    }
};

} // namespace expression_paren

using namespace expression_paren;

class ExpressionParen : public TidyCheck {
public:
    [[maybe_unused]] explicit ExpressionParen(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ExpressionParen; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Parenthesize complex expressions to force evaluation precedence in the order you intend";
    }
    std::string name() const override { return "ExpressionParen"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Parenthesize complex expressions to force evaluation precedence in the order you intend";
    }
};

REGISTER(ExpressionParen, ExpressionParen, TidyKind::Synthesis)
