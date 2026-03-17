// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w486_shift_overflow {

static const Expression& unwrapConversions(const Expression& expr) {
    if (expr.kind == ExpressionKind::Conversion)
        return unwrapConversions(expr.as<ConversionExpression>().operand());
    return expr;
}

static bool hasShiftOverflow(const Expression& expr, bitwidth_t lhsWidth) {
    auto& e = unwrapConversions(expr);
    if (e.kind == ExpressionKind::BinaryOp) {
        auto& bin = e.as<BinaryExpression>();
        if (OpInfo::isShift(bin.op)) {
            auto& leftOp = unwrapConversions(bin.left());
            auto leftWidth = leftOp.type->getBitWidth();
            // Rule A: shift on narrow operand (≤ 5 bits)
            if (leftWidth <= 5)
                return true;
            // Rule B: shift result wider than assignment LHS (and LHS > 1 bit)
            if (lhsWidth > 1 && e.type->getBitWidth() > lhsWidth)
                return true;
        }
        // Recurse into sub-expressions
        if (hasShiftOverflow(bin.left(), lhsWidth) || hasShiftOverflow(bin.right(), lhsWidth))
            return true;
    }
    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (expr.bad()) return;
        auto lhsWidth = expr.left().type->getBitWidth();
        if (hasShiftOverflow(expr.right(), lhsWidth))
            diags.add(diag::LintW486ShiftOverflow, expr.sourceRange.start());
    }
};

} // namespace lint_w486_shift_overflow

using namespace lint_w486_shift_overflow;

class LintW486ShiftOverflow : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW486ShiftOverflow(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW486ShiftOverflow; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports shift overflow operations";
    }
    std::string name() const override { return "LintW486ShiftOverflow"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports shift overflow operations";
    }
};

REGISTER(LintW486ShiftOverflow, LintW486ShiftOverflow, TidyKind::Synthesis)
