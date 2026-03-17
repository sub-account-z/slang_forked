// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace zero_replication_multiplier {

static bool isZeroReplicationCount(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (!IntegerLiteral::isKind(unwrapped.kind))
        return false;

    auto value = unwrapped.as<IntegerLiteral>().getValue().as<int32_t>();
    return value && *value == 0;
}

static std::optional<SourceLocation> findZeroReplication(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    switch (unwrapped.kind) {
        case ExpressionKind::UnaryOp:
            return findZeroReplication(unwrapped.as<UnaryExpression>().operand());
        case ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<BinaryExpression>();
            if (auto location = findZeroReplication(binary.left()))
                return location;
            return findZeroReplication(binary.right());
        }
        case ExpressionKind::ConditionalOp: {
            auto& conditional = unwrapped.as<ConditionalExpression>();
            for (auto& condition : conditional.conditions) {
                if (auto location = findZeroReplication(*condition.expr))
                    return location;
            }

            if (auto location = findZeroReplication(conditional.left()))
                return location;
            return findZeroReplication(conditional.right());
        }
        case ExpressionKind::Concatenation:
            for (auto operand : unwrapped.as<ConcatenationExpression>().operands()) {
                if (auto location = findZeroReplication(*operand))
                    return location;
            }
            return std::nullopt;
        case ExpressionKind::Replication: {
            auto& replication = unwrapped.as<ReplicationExpression>();
            if (isZeroReplicationCount(replication.count()))
                return replication.sourceRange.start();

            if (auto location = findZeroReplication(replication.count()))
                return location;
            return findZeroReplication(replication.concat());
        }
        default:
            return std::nullopt;
    }
}

static bool isZeroLiteralSyntax(const syntax::ExpressionSyntax& expr) {
    switch (expr.kind) {
        case SyntaxKind::IntegerLiteralExpression:
            return expr.as<LiteralExpressionSyntax>().literal.rawText() == "0";
        case SyntaxKind::IntegerVectorExpression:
            return expr.as<IntegerVectorExpressionSyntax>().value.rawText() == "0";
        default:
            return false;
    }
}

struct ZeroReplicationSyntaxVisitor : public SyntaxVisitor<ZeroReplicationSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const MultipleConcatenationExpressionSyntax& syntax) {
        if (!location && isZeroLiteralSyntax(*syntax.expression))
            location = syntax.expression->sourceRange().start();

        if (!location)
            visitDefault(syntax);
    }
};

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct AssignmentSyntaxVisitor : public SyntaxVisitor<AssignmentSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const BinaryExpressionSyntax& syntax) {
        if (!location && isAssignmentSyntaxKind(syntax.kind)) {
            ZeroReplicationSyntaxVisitor visitor;
            syntax.right->visit(visitor);
            if (visitor.location) {
                location = visitor.location;
                return;
            }
        }

        if (!location)
            visitDefault(syntax);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (auto location = findZeroReplication(expr.right()))
            diags.add(diag::ZeroReplicationMultiplier, *location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (auto* syntax = symbol.getSyntax()) {
            AssignmentSyntaxVisitor syntaxVisitor;
            syntax->visit(syntaxVisitor);
            if (syntaxVisitor.location)
                diags.add(diag::ZeroReplicationMultiplier, *syntaxVisitor.location);
        }
        visitDefault(symbol);
    }
};

} // namespace zero_replication_multiplier

using namespace zero_replication_multiplier;

class ZeroReplicationMultiplier : public TidyCheck {
public:
    [[maybe_unused]] explicit ZeroReplicationMultiplier(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ZeroReplicationMultiplier; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports replications with a zero replication multiplier in Verilog";
    }
    std::string name() const override { return "ZeroReplicationMultiplier"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports replications with a zero replication multiplier in Verilog";
    }
};

REGISTER(ZeroReplicationMultiplier, ZeroReplicationMultiplier, TidyKind::Synthesis)
