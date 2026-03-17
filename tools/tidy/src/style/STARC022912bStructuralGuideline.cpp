// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022912b_structural_guideline {

static const Symbol* getInitializerSymbol(const ForLoopStatement& stmt) {
    if (!stmt.loopVars.empty())
        return stmt.loopVars.front();

    if (!stmt.initializers.empty() && stmt.initializers.front()->kind == ExpressionKind::Assignment)
        return stmt.initializers.front()->as<AssignmentExpression>().left().getSymbolReference();

    return nullptr;
}

static bool isCompileTimeLoopBound(const Expression& expr, const Symbol* loopVar) {
    bool ok = true;
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& named) {
        auto* referenced = named.getSymbolReference();
        if (!referenced || referenced == loopVar)
            return;

        if (referenced->kind == SymbolKind::Parameter || referenced->kind == SymbolKind::TypeParameter ||
            referenced->kind == SymbolKind::Genvar)
            return;

        ok = false;
    }));
    return ok;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ForLoopStatement& stmt) {
        if (!stmt.stopExpr)
            return;

        auto* loopVar = getInitializerSymbol(stmt);
        if (!loopVar)
            return;

        if (!isCompileTimeLoopBound(*stmt.stopExpr, loopVar))
            diags.add(diag::STARC022912bStructuralGuideline, stmt.stopExpr->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc022912b_structural_guideline

using namespace starc022912b_structural_guideline;

class STARC022912bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022912bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022912bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "For-loop termination conditions should use compile-time constant bounds";
    }
    std::string name() const override { return "STARC022912bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects for-loop stop conditions that depend on runtime variables";
    }
};

REGISTER(STARC022912bStructuralGuideline, STARC022912bStructuralGuideline, TidyKind::Style)
