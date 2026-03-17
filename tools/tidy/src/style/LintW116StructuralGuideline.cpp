// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w116_structural_guideline {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        for (auto& member : symbol.members()) {
            if (member.kind == SymbolKind::ContinuousAssign) {
                auto& ca = member.as<ContinuousAssignSymbol>();
                auto& assignment = ca.getAssignment();
                if (assignment.kind == ExpressionKind::Assignment)
                    checkExpr(assignment.as<AssignmentExpression>().right());
            }
        }
    }

    void checkExpr(const Expression& expr) {
        auto& e = unwrapConversions(expr);
        if (e.kind == ExpressionKind::BinaryOp) {
            auto& bin = e.as<BinaryExpression>();
            auto op = bin.op;
            if (op == BinaryOperator::Add || op == BinaryOperator::Subtract ||
                op == BinaryOperator::Multiply || op == BinaryOperator::Divide ||
                op == BinaryOperator::Mod || op == BinaryOperator::BinaryAnd ||
                op == BinaryOperator::BinaryOr || op == BinaryOperator::BinaryXor ||
                op == BinaryOperator::BinaryXnor) {
                auto& left = unwrapConversions(bin.left());
                auto& right = unwrapConversions(bin.right());
                if (left.type->isIntegral() && right.type->isIntegral()) {
                    auto lw = left.type->getBitWidth();
                    auto rw = right.type->getBitWidth();
                    if (lw > 0 && rw > 0 && lw != rw) {
                        diags.add(diag::LintW116StructuralGuideline,
                                  bin.sourceRange.start());
                        return;
                    }
                }
            }
            checkExpr(bin.left());
            checkExpr(bin.right());
        }
    }
};

} // namespace lint_w116_structural_guideline

using namespace lint_w116_structural_guideline;

class LintW116StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW116StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW116StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the unequal length operands in the bit-wise logical, arithmetic, and ternary operators";
    }
    std::string name() const override { return "LintW116StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the unequal length operands in the bit-wise logical, arithmetic, and ternary operators";
    }
};

REGISTER(LintW116StructuralGuideline, LintW116StructuralGuideline, TidyKind::Style)
