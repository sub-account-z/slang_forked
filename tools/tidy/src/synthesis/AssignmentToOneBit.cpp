// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace assignment_to_one_bit {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool isUnsizedZeroOrOne(const Expression& expr) {
    if (!hasUsableType(expr))
        return false;

    auto& unwrapped = expr.unwrapImplicitConversions();
    if (!IntegerLiteral::isKind(unwrapped.kind) || !unwrapped.isUnsizedInteger())
        return false;

    auto& literal = unwrapped.as<IntegerLiteral>();
    auto value = literal.getValue().as<int32_t>();
    return value && (*value == 0 || *value == 1);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment || !hasUsableType(assignment->left()))
            return;

        if (assignment->left().type->getBitWidth() == 1 &&
            isUnsizedZeroOrOne(assignment->right())) {
            diags.add(diag::AssignmentToOneBit, symbol.location);
        }
    }

    void handle(const AssignmentExpression& expr) {
        if (!hasUsableType(expr.left())) {
            visitDefault(expr);
            return;
        }

        auto lhsWidth = expr.left().type->getBitWidth();
        if (lhsWidth == 1 && isUnsizedZeroOrOne(expr.right())) {
            auto location = getExpressionSourceLocation(expr.left()).value_or(expr.sourceRange.start());
            diags.add(diag::AssignmentToOneBit, location);
        }
        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace assignment_to_one_bit

using namespace assignment_to_one_bit;

class AssignmentToOneBit : public TidyCheck {
public:
    [[maybe_unused]] explicit AssignmentToOneBit(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::AssignmentToOneBit; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Assigning a 0 or 1 (32-bits) to a 1 bit is not allowed";
    }
    std::string name() const override { return "AssignmentToOneBit"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Assigning a 0 or 1 (32-bits) to a 1 bit is not allowed";
    }
};

REGISTER(AssignmentToOneBit, AssignmentToOneBit, TidyKind::Synthesis)
