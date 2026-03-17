// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/BlockSymbols.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace always_combinational_exhaustive {

using AssignedSet = std::unordered_set<const ValueSymbol*>;

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ConversionExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ConversionExpression>().operand());

    if (AssignmentExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<AssignmentExpression>().left());

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static void collectAssignedSymbols(const Statement& statement, AssignedSet& assigned) {
    switch (statement.kind) {
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list)
                collectAssignedSymbols(*child, assigned);
            return;
        case StatementKind::Block:
            collectAssignedSymbols(statement.as<BlockStatement>().body, assigned);
            return;
        case StatementKind::ExpressionStatement:
            statement.as<ExpressionStatement>().expr.visit(makeVisitor(
                [&](auto&, const AssignmentExpression& expr) {
                    auto* base = getBaseValueSymbol(expr.left());
                    if (base)
                        assigned.emplace(base);
                }));
            return;
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            collectAssignedSymbols(conditional.ifTrue, assigned);
            if (conditional.ifFalse)
                collectAssignedSymbols(*conditional.ifFalse, assigned);
            return;
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            for (auto& item : caseStmt.items)
                collectAssignedSymbols(*item.stmt, assigned);
            if (caseStmt.defaultCase)
                collectAssignedSymbols(*caseStmt.defaultCase, assigned);
            return;
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            for (auto& item : caseStmt.items)
                collectAssignedSymbols(*item.stmt, assigned);
            if (caseStmt.defaultCase)
                collectAssignedSymbols(*caseStmt.defaultCase, assigned);
            return;
        }
        case StatementKind::Timed:
            collectAssignedSymbols(statement.as<TimedStatement>().stmt, assigned);
            return;
        default:
            return;
    }
}

static bool hasTerminalElse(const ConditionalStatement& stmt) {
    if (!stmt.ifFalse)
        return false;

    auto& ifFalse = *stmt.ifFalse;
    if (ifFalse.kind != StatementKind::Conditional)
        return true;

    return hasTerminalElse(ifFalse.as<ConditionalStatement>());
}

static AssignedSet intersectAssigned(const AssignedSet& left, const AssignedSet& right) {
    AssignedSet result;
    for (auto* value : left) {
        if (right.count(value))
            result.emplace(value);
    }
    return result;
}

static AssignedSet analyzeStatement(const Statement& statement, const AssignedSet& assignedBefore,
                                    Diagnostics& diags, bool skipConditionalCheck = false) {
    switch (statement.kind) {
        case StatementKind::List: {
            AssignedSet current = assignedBefore;
            for (auto* child : statement.as<StatementList>().list)
                current = analyzeStatement(*child, current, diags);
            return current;
        }
        case StatementKind::Block:
            return analyzeStatement(statement.as<BlockStatement>().body, assignedBefore, diags);
        case StatementKind::ExpressionStatement: {
            AssignedSet current = assignedBefore;
            collectAssignedSymbols(statement, current);
            return current;
        }
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            if (!skipConditionalCheck && !hasTerminalElse(conditional)) {
                AssignedSet assignedInConditional;
                collectAssignedSymbols(statement, assignedInConditional);
                for (auto* value : assignedInConditional) {
                    if (!assignedBefore.count(value)) {
                        diags.add(diag::AlwaysCombinationalExhaustive,
                                  conditional.sourceRange.start());
                        break;
                    }
                }
            }

            auto trueAssigned = analyzeStatement(conditional.ifTrue, assignedBefore, diags);
            auto falseAssigned = conditional.ifFalse ?
                                     analyzeStatement(*conditional.ifFalse, assignedBefore, diags,
                                                      conditional.ifFalse->kind == StatementKind::Conditional) :
                                     assignedBefore;
            return intersectAssigned(trueAssigned, falseAssigned);
        }
        case StatementKind::Timed:
            return analyzeStatement(statement.as<TimedStatement>().stmt, assignedBefore, diags,
                                    skipConditionalCheck);
        default:
            return assignedBefore;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysComb)
            return;

        AssignedSet assignedBefore;
        analyzeStatement(symbol.getBody(), assignedBefore, diags);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace always_combinational_exhaustive

using namespace always_combinational_exhaustive;

class AlwaysCombinationalExhaustive : public TidyCheck {
public:
    [[maybe_unused]] explicit AlwaysCombinationalExhaustive(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::AlwaysCombinationalExhaustive; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The conditions of an if/unique-if/priority-if construct inside an always_comb block should be exh...";
    }
    std::string name() const override { return "AlwaysCombinationalExhaustive"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The conditions of an if/unique-if/priority-if construct inside an always_comb block should be exh...";
    }
};

REGISTER(AlwaysCombinationalExhaustive, AlwaysCombinationalExhaustive, TidyKind::Synthesis)
