// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"

using namespace slang;
using namespace slang::ast;

namespace starc022351_structural_guideline {

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

static bool isLiteralDriven(const Statement& stmt) {
    bool found = false;
    stmt.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
        if (found)
            return;

        auto& rhs = expr.right().unwrapImplicitConversions();
        if (rhs.kind == ExpressionKind::IntegerLiteral ||
            rhs.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral) {
            found = true;
        }
    }));
    return found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;
        if (symbol.getBody().kind != StatementKind::Timed)
            return;

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto* cond = getTopConditional(timed.stmt);
        if (!cond || !cond->ifFalse)
            return;

        if (isLiteralDriven(*cond->ifFalse))
            diags.add(diag::STARC022351StructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022351_structural_guideline

using namespace starc022351_structural_guideline;

class STARC022351StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022351StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022351StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not drive the non-reset branch of sequential logic with hard-coded literals";
    }
    std::string name() const override { return "STARC022351StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects literal-only data assignments in the non-reset sequential branch";
    }
};

REGISTER(STARC022351StructuralGuideline, STARC022351StructuralGuideline, TidyKind::Style)
