// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/LoopStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_multiassign_noblocking_signal {

static void reportAssignmentStyleViolation(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LINTMultiassignNoblockingSignal, location);
}

static bool hasStyleViolation(const Statement& statement, ProceduralBlockKind procedureKind) {
    switch (statement.kind) {
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list) {
                if (hasStyleViolation(*child, procedureKind))
                    return true;
            }
            return false;
        case StatementKind::Block:
            return hasStyleViolation(statement.as<BlockStatement>().body, procedureKind);
        case StatementKind::Timed:
            return hasStyleViolation(statement.as<TimedStatement>().stmt, procedureKind);
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            return hasStyleViolation(conditional.ifTrue, procedureKind) ||
                   (conditional.ifFalse && hasStyleViolation(*conditional.ifFalse, procedureKind));
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            for (auto& item : caseStmt.items) {
                if (hasStyleViolation(*item.stmt, procedureKind))
                    return true;
            }
            return caseStmt.defaultCase && hasStyleViolation(*caseStmt.defaultCase, procedureKind);
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            for (auto& item : caseStmt.items) {
                if (hasStyleViolation(*item.stmt, procedureKind))
                    return true;
            }
            return caseStmt.defaultCase && hasStyleViolation(*caseStmt.defaultCase, procedureKind);
        }
        case StatementKind::ForLoop:
            return hasStyleViolation(statement.as<ForLoopStatement>().body, procedureKind);
        case StatementKind::ExpressionStatement: {
            bool foundViolation = false;
            statement.as<ExpressionStatement>().expr.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
                if (procedureKind == ProceduralBlockKind::AlwaysComb && expr.isNonBlocking())
                    foundViolation = true;
                else if (procedureKind == ProceduralBlockKind::AlwaysFF && !expr.isNonBlocking())
                    foundViolation = true;
            }));
            return foundViolation;
        }
        default:
            return false;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind == ProceduralBlockKind::Always && !symbol.isFromAssertion) {
            reportAssignmentStyleViolation(diags, symbol.location);
            return;
        }

        if (hasStyleViolation(symbol.getBody(), symbol.procedureKind))
            reportAssignmentStyleViolation(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_multiassign_noblocking_signal

using namespace lint_multiassign_noblocking_signal;

class LINTMultiassignNoblockingSignal : public TidyCheck {
public:
    [[maybe_unused]] explicit LINTMultiassignNoblockingSignal(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LINTMultiassignNoblockingSignal; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "multi-assignment scan over procedural blocks is feasible in AST";
    }
    std::string name() const override { return "LINTMultiassignNoblockingSignal"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "multi-assignment scan over procedural blocks is feasible in AST";
    }
};

REGISTER(LINTMultiassignNoblockingSignal, LINTMultiassignNoblockingSignal, TidyKind::Style)
