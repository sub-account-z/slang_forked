// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace multi_op_in_module {

static void reportMultiOperatorCase(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::MultiOpInModule, location);
}

static bool isRelevantBinary(BinaryOperator op) {
    switch (op) {
        case BinaryOperator::Add:
        case BinaryOperator::Subtract:
        case BinaryOperator::Multiply:
        case BinaryOperator::Divide:
        case BinaryOperator::Mod:
        case BinaryOperator::BinaryAnd:
        case BinaryOperator::BinaryOr:
        case BinaryOperator::BinaryXor:
        case BinaryOperator::BinaryXnor:
        case BinaryOperator::LogicalShiftLeft:
        case BinaryOperator::LogicalShiftRight:
        case BinaryOperator::ArithmeticShiftLeft:
        case BinaryOperator::ArithmeticShiftRight:
            return true;
        default:
            return false;
    }
}

static int countRelevantOperators(const Expression& expr) {
    int count = 0;
    expr.visit(makeVisitor([&](auto&, const BinaryExpression& binary) {
        if (isRelevantBinary(binary.op))
            count++;
    }));
    return count;
}

static bool hasNestedRelevantOperator(const BinaryExpression& expr) {
    if (!isRelevantBinary(expr.op))
        return false;

    return countRelevantOperators(expr.left()) > 0 || countRelevantOperators(expr.right()) > 0;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const BinaryExpression& expr) {
        if (hasNestedRelevantOperator(expr))
            reportMultiOperatorCase(diags, expr.sourceRange.start());
    }
};

} // namespace multi_op_in_module

using namespace multi_op_in_module;

class MultiOpInModule : public TidyCheck {
public:
    [[maybe_unused]] explicit MultiOpInModule(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::MultiOpInModule; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Circuit of multiple operators are generated in the same module";
    }
    std::string name() const override { return "MultiOpInModule"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Circuit of multiple operators are generated in the same module";
    }
};

REGISTER(MultiOpInModule, MultiOpInModule, TidyKind::Synthesis)
