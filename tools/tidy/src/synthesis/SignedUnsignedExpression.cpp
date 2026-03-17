// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace signed_unsigned_expression {

static bool isSignedResult(const Expression& expr) {
    return expr.type && expr.type->isSigned();
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const BinaryExpression& expr) {
        if (expr.bad()) return;
        if (!OpInfo::isShift(expr.op))
            return;

        bool leftSigned = isSignedResult(expr.left());
        if ((expr.op == BinaryOperator::ArithmeticShiftLeft ||
             expr.op == BinaryOperator::ArithmeticShiftRight) &&
            !leftSigned) {
            diags.add(diag::SignedUnsignedExpression, expr.sourceRange.start());
            return;
        }

        if ((expr.op == BinaryOperator::LogicalShiftLeft ||
             expr.op == BinaryOperator::LogicalShiftRight) &&
            leftSigned) {
            diags.add(diag::SignedUnsignedExpression, expr.sourceRange.start());
        }
    }
};

} // namespace signed_unsigned_expression

using namespace signed_unsigned_expression;

class SignedUnsignedExpression : public TidyCheck {
public:
    [[maybe_unused]] explicit SignedUnsignedExpression(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SignedUnsignedExpression; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Logical and arithmetic shift operation detection on signed and unsigned operand(s) or expression(...";
    }
    std::string name() const override { return "SignedUnsignedExpression"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Logical and arithmetic shift operation detection on signed and unsigned operand(s) or expression(...";
    }
};

REGISTER(SignedUnsignedExpression, SignedUnsignedExpression, TidyKind::Synthesis)
