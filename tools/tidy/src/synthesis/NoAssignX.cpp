// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace no_assign_x {

static bool containsXLiteral(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (unwrapped.kind == ExpressionKind::IntegerLiteral)
        return unwrapped.as<IntegerLiteral>().getValue().countXs() > 0;

    if (unwrapped.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral)
        return exactlyEqual(unwrapped.as<UnbasedUnsizedIntegerLiteral>().getLiteralValue(), logic_t::x);

    return false;
}

static bool containsXLiteralRecursive(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    switch (unwrapped.kind) {
        case ExpressionKind::IntegerLiteral:
        case ExpressionKind::UnbasedUnsizedIntegerLiteral:
            return containsXLiteral(unwrapped);
        case ExpressionKind::Conversion:
            return containsXLiteralRecursive(unwrapped.as<ConversionExpression>().operand());
        case ExpressionKind::UnaryOp:
            return containsXLiteralRecursive(unwrapped.as<UnaryExpression>().operand());
        case ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<BinaryExpression>();
            return containsXLiteralRecursive(binary.left()) || containsXLiteralRecursive(binary.right());
        }
        case ExpressionKind::ConditionalOp: {
            auto& conditional = unwrapped.as<ConditionalExpression>();
            for (auto& condition : conditional.conditions) {
                if (containsXLiteralRecursive(*condition.expr))
                    return true;
            }

            return containsXLiteralRecursive(conditional.left()) ||
                   containsXLiteralRecursive(conditional.right());
        }
        case ExpressionKind::Concatenation:
            for (auto operand : unwrapped.as<ConcatenationExpression>().operands()) {
                if (containsXLiteralRecursive(*operand))
                    return true;
            }
            return false;
        case ExpressionKind::Replication: {
            auto& replication = unwrapped.as<ReplicationExpression>();
            return containsXLiteralRecursive(replication.count()) ||
                   containsXLiteralRecursive(replication.concat());
        }
        default:
            return false;
    }
}

static bool tokenContainsX(parsing::Token token) {
    auto text = std::string(token.rawText());
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return text.find('x') != std::string::npos;
}

struct XLiteralSyntaxVisitor : public SyntaxVisitor<XLiteralSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const LiteralExpressionSyntax& syntax) {
        if (!location && tokenContainsX(syntax.literal))
            location = syntax.literal.location();
    }

    void handle(const IntegerVectorExpressionSyntax& syntax) {
        if (!location && tokenContainsX(syntax.value))
            location = syntax.value.location();
    }

    void visitDefault(const SyntaxNode& node) {
        if (!location)
            SyntaxVisitor<XLiteralSyntaxVisitor>::visitDefault(node);
    }
};

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct AssignmentSyntaxVisitor : public SyntaxVisitor<AssignmentSyntaxVisitor> {
    std::vector<SourceLocation> locations;

    void handle(const BinaryExpressionSyntax& syntax) {
        if (isAssignmentSyntaxKind(syntax.kind)) {
            XLiteralSyntaxVisitor visitor;
            syntax.right->visit(visitor);
            if (visitor.location)
                locations.push_back(*visitor.location);
        }

        visitDefault(syntax);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (containsXLiteralRecursive(expr.right()))
            diags.add(diag::NoAssignX, expr.right().sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (auto* syntax = symbol.getSyntax()) {
            AssignmentSyntaxVisitor syntaxVisitor;
            syntax->visit(syntaxVisitor);
            for (auto location : syntaxVisitor.locations)
                diags.add(diag::NoAssignX, location);
        }
        visitDefault(symbol);
    }
};

} // namespace no_assign_x

using namespace no_assign_x;

class NoAssignX : public TidyCheck {
public:
    [[maybe_unused]] explicit NoAssignX(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoAssignX; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure RHS of the assignment does not contains 'X'";
    }
    std::string name() const override { return "NoAssignX"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure RHS of the assignment does not contains 'X'";
    }
};

REGISTER(NoAssignX, NoAssignX, TidyKind::Synthesis)
