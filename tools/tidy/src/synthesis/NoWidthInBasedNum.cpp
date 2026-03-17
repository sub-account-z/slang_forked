// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace no_width_in_based_num {

static bool isBasedUnsizedLiteral(const IntegerLiteral& literal) {
    return literal.isDeclaredUnsized && literal.syntax &&
           literal.syntax->kind == slang::syntax::SyntaxKind::IntegerVectorExpression;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const IntegerLiteral& literal) {
        if (!isBasedUnsizedLiteral(literal))
            return;

        diags.add(diag::NoWidthInBasedNum, literal.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_width_in_based_num

using namespace no_width_in_based_num;

class NoWidthInBasedNum : public TidyCheck {
public:
    [[maybe_unused]] explicit NoWidthInBasedNum(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoWidthInBasedNum; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Width should be specified for all based numbers";
    }
    std::string name() const override { return "NoWidthInBasedNum"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Width should be specified for all based numbers";
    }
};

REGISTER(NoWidthInBasedNum, NoWidthInBasedNum, TidyKind::Synthesis)
