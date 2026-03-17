// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w496a_tristate_usage {

static bool containsHighImpedance(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], logic_t::z))
            return true;
    }

    return false;
}

static bool containsZLiteral(const Expression& expr) {
    struct ZLiteralFinder : ASTVisitor<ZLiteralFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) {
            found = containsHighImpedance(lit.getValue());
        }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = exactlyEqual(lit.getLiteralValue(), logic_t::z);
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

static bool comparesAgainstTristate(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    auto* binary = unwrapped.as_if<BinaryExpression>();
    if (!binary)
        return false;

    return containsZLiteral(binary->left()) || containsZLiteral(binary->right());
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ConditionalStatement& statement) {
        for (auto& condition : statement.conditions) {
            if (comparesAgainstTristate(*condition.expr)) {
                diags.add(diag::LintW496aTristateUsage, condition.expr->sourceRange.start());
                return;
            }
        }

        visitDefault(statement);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w496a_tristate_usage

using namespace lint_w496a_tristate_usage;

class LintW496aTristateUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW496aTristateUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW496aTristateUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports comparison to a tristate in a condition expression";
    }
    std::string name() const override { return "LintW496aTristateUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports comparison to a tristate in a condition expression";
    }
};

REGISTER(LintW496aTristateUsage, LintW496aTristateUsage, TidyKind::Synthesis)
