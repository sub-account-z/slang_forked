// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022912d_structural_guideline {

static bool isConstantTrue(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (auto* cv = unwrapped.getConstant())
        return cv->isTrue();

    if (unwrapped.kind == ExpressionKind::IntegerLiteral)
        return unwrapped.as<IntegerLiteral>().getValue().as<int32_t>() != 0;

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ForLoopStatement& stmt) {
        if (!stmt.stopExpr)
            return;

        if (isConstantTrue(*stmt.stopExpr))
            diags.add(diag::STARC022912dStructuralGuideline, stmt.stopExpr->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022912d_structural_guideline

using namespace starc022912d_structural_guideline;

class STARC022912dStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022912dStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022912dStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "For-loop termination conditions must not be constant true";
    }
    std::string name() const override { return "STARC022912dStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects for-loops whose stop condition is permanently true";
    }
};

REGISTER(STARC022912dStructuralGuideline, STARC022912dStructuralGuideline, TidyKind::Style)
