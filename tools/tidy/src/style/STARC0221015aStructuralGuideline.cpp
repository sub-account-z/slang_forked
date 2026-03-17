// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace starc0221015a_structural_guideline {

static bool containsUnknownBits(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (value[(int32_t)index].isUnknown())
            return true;
    }

    return false;
}

static bool containsUnknownAssignedLiteral(const Expression& expr) {
    struct UnknownLiteralFinder : ASTVisitor<UnknownLiteralFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) {
            found = found || containsUnknownBits(lit.getValue());
        }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = found || lit.getLiteralValue().isUnknown();
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (containsUnknownAssignedLiteral(expr.right())) {
            diags.add(diag::STARC0221015aStructuralGuideline, expr.sourceRange.start());
            return;
        }

        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0221015a_structural_guideline

using namespace starc0221015a_structural_guideline;

class STARC0221015aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0221015aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0221015aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not assign literal values that contain unknown or don't-care bits";
    }
    std::string name() const override { return "STARC0221015aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects assignments of literals containing X, Z, ?, U, W, H, L, or - digits";
    }
};

REGISTER(STARC0221015aStructuralGuideline, STARC0221015aStructuralGuideline, TidyKind::Style)
