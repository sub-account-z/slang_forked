// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace non_const_compare {

static bool isConstExpr(const Expression& expr) {
    auto* cv = expr.getConstant();
    return cv && *cv;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct WildcardVisitor : public ASTVisitor<WildcardVisitor, true, true> {
            bool found = false;
            SourceLocation loc;

            void handle(const BinaryExpression& expr) {
                if (found)
                    return;
                if (expr.op == BinaryOperator::WildcardEquality ||
                    expr.op == BinaryOperator::WildcardInequality) {
                    if (!isConstExpr(expr.right())) {
                        found = true;
                        loc = expr.sourceRange.start();
                    }
                }
            }

            void handle(const InsideExpression& expr) {
                if (found)
                    return;
                for (auto* range : expr.rangeList()) {
                    if (!isConstExpr(*range)) {
                        found = true;
                        loc = expr.sourceRange.start();
                        return;
                    }
                }
            }
        };

        WildcardVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::NonConstCompare, v.loc);
    }
};

} // namespace non_const_compare

using namespace non_const_compare;

class NonConstCompare : public TidyCheck {
public:
    [[maybe_unused]] explicit NonConstCompare(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NonConstCompare; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Right operand of the wildcard equality/inequality operator (==?, !=?) and inside operator is not ...";
    }
    std::string name() const override { return "NonConstCompare"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Right operand of the wildcard equality/inequality operator (==?, !=?) and inside operator is not ...";
    }
};

REGISTER(NonConstCompare, NonConstCompare, TidyKind::Synthesis)
