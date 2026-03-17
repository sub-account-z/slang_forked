// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w480_structural_guideline {

static const Symbol* getInitializerSymbol(const ForLoopStatement& stmt) {
    if (!stmt.loopVars.empty())
        return stmt.loopVars.front();

    if (!stmt.initializers.empty() && stmt.initializers.front()->kind == ExpressionKind::Assignment)
        return stmt.initializers.front()->as<AssignmentExpression>().left().getSymbolReference();

    return nullptr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const slang::ast::ForLoopStatement& stmt) {
        auto* initSymbol = getInitializerSymbol(stmt);
        auto* loopVar = initSymbol ? initSymbol->as_if<ValueSymbol>() : nullptr;
        if (!loopVar)
            return;

        auto& type = loopVar->getType().getCanonicalType();
        if (type.kind == SymbolKind::PredefinedIntegerType) {
            auto integerKind = type.as<PredefinedIntegerType>().integerKind;
            if (integerKind == PredefinedIntegerType::Integer) {
                diags.add(diag::LintW480StructuralGuideline, loopVar->location);
            }
        }
    }
};

} // namespace lint_w480_structural_guideline

using namespace lint_w480_structural_guideline;

class LintW480StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW480StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW480StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that the loop index is of integer type";
    }
    std::string name() const override { return "LintW480StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that the loop index is of integer type";
    }
};

REGISTER(LintW480StructuralGuideline, LintW480StructuralGuideline, TidyKind::Style)
