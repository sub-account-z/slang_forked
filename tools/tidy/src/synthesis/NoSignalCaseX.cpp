// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

using namespace slang;
using namespace slang::ast;

namespace no_signal_case_x {

static bool containsSignalReference(const Expression& expr) {
    struct SignalVisitor : ASTVisitor<SignalVisitor, true, true, false, true> {
        bool foundSignal = false;

        void handle(const NamedValueExpression& expr) {
            if (expr.getSymbolReference())
                foundSignal = true;
        }
    } visitor;

    expr.visit(visitor);
    return visitor.foundSignal;
}

static bool isWildcardCase(const CaseStatement& stmt) {
    return stmt.condition == CaseStatementCondition::WildcardXOrZ ||
           stmt.condition == CaseStatementCondition::WildcardJustZ;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (!isWildcardCase(stmt))
            return;

        for (const auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                if (expr && containsSignalReference(*expr)) {
                    diags.add(diag::NoSignalCaseX, expr->sourceRange.start());
                    return;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_signal_case_x

using namespace no_signal_case_x;

class NoSignalCaseX : public TidyCheck {
public:
    [[maybe_unused]] explicit NoSignalCaseX(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoSignalCaseX; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use signals in casex and casez constructs";
    }
    std::string name() const override { return "NoSignalCaseX"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use signals in casex and casez constructs";
    }
};

REGISTER(NoSignalCaseX, NoSignalCaseX, TidyKind::Synthesis)
