// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022912c_structural_guideline {

static const Symbol* getAssignedSymbol(const Expression& expr) {
    if (expr.kind == ExpressionKind::Assignment)
        return expr.as<AssignmentExpression>().left().getSymbolReference();

    if (expr.kind == ExpressionKind::UnaryOp)
        return expr.as<UnaryExpression>().operand().getSymbolReference();

    return nullptr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ForLoopStatement& stmt) {
        for (auto* loopVar : stmt.loopVars) {
            bool modifiedInBody = false;
            stmt.body.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
                auto* assigned = expr.left().getSymbolReference();
                if (assigned == loopVar)
                    modifiedInBody = true;
            }));

            if (modifiedInBody) {
                diags.add(diag::STARC022912cStructuralGuideline, stmt.sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022912c_structural_guideline

using namespace starc022912c_structural_guideline;

class STARC022912cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022912cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022912cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not modify the loop control variable inside the loop body";
    }
    std::string name() const override { return "STARC022912cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects assignments to the for-loop index from within the loop body";
    }
};

REGISTER(STARC022912cStructuralGuideline, STARC022912cStructuralGuideline, TidyKind::Style)
