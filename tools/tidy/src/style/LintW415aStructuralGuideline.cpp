// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/LoopStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_map>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace lint_w415a_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isPartialAssignment(const Expression& expr) {
    return ElementSelectExpression::isKind(expr.kind) || RangeSelectExpression::isKind(expr.kind);
}

static bool isStaticLiteralAssignment(const Expression& expr) {
    auto* constant = expr.getConstant();
    return constant && *constant;
}

struct AssignmentInfo {
    bool partial = false;
    bool staticLiteral = false;
    SourceLocation location;
    std::vector<size_t> conditions;
};

enum class ConditionKind {
    Truthy,
    Falsy,
    Equals,
    NotEquals
};

struct ConditionInfo {
    const ValueSymbol* symbol = nullptr;
    ConditionKind kind;
    std::string valueText;
};

static std::optional<ConditionInfo> getConditionInfo(const Expression& expr, bool inverted = false) {
    if (auto* base = getBaseValueSymbol(expr)) {
        return ConditionInfo{base, inverted ? ConditionKind::Falsy : ConditionKind::Truthy, {}};
    }

    if (UnaryExpression::isKind(expr.kind)) {
        auto& unary = expr.as<UnaryExpression>();
        if (unary.op == UnaryOperator::LogicalNot)
            return getConditionInfo(unary.operand(), !inverted);
    }

    if (!BinaryExpression::isKind(expr.kind))
        return std::nullopt;

    auto& binary = expr.as<BinaryExpression>();
    auto* leftBase = getBaseValueSymbol(binary.left());
    auto* rightBase = getBaseValueSymbol(binary.right());
    auto* leftConst = binary.left().getConstant();
    auto* rightConst = binary.right().getConstant();

    const ValueSymbol* symbol = nullptr;
    const ConstantValue* value = nullptr;
    if (leftBase && rightConst && *rightConst) {
        symbol = leftBase;
        value = rightConst;
    }
    else if (rightBase && leftConst && *leftConst) {
        symbol = rightBase;
        value = leftConst;
    }
    else {
        return std::nullopt;
    }

    ConditionKind kind;
    switch (binary.op) {
        case BinaryOperator::Equality:
        case BinaryOperator::CaseEquality:
            kind = inverted ? ConditionKind::NotEquals : ConditionKind::Equals;
            break;
        case BinaryOperator::Inequality:
        case BinaryOperator::CaseInequality:
            kind = inverted ? ConditionKind::Equals : ConditionKind::NotEquals;
            break;
        default:
            return std::nullopt;
    }

    return ConditionInfo{symbol, kind, value->toString()};
}

static bool areMutuallyExclusive(const ConditionInfo& left, const ConditionInfo& right) {
    if (left.symbol != right.symbol)
        return false;

    if ((left.kind == ConditionKind::Truthy && right.kind == ConditionKind::Falsy) ||
        (left.kind == ConditionKind::Falsy && right.kind == ConditionKind::Truthy)) {
        return true;
    }

    if (left.kind == ConditionKind::Equals && right.kind == ConditionKind::Equals)
        return left.valueText != right.valueText;

    if (left.kind == ConditionKind::Equals && right.kind == ConditionKind::NotEquals)
        return left.valueText == right.valueText;

    if (left.kind == ConditionKind::NotEquals && right.kind == ConditionKind::Equals)
        return left.valueText == right.valueText;

    return false;
}

static bool areMutuallyExclusive(const AssignmentInfo& left, const AssignmentInfo& right,
                                 const std::vector<ConditionInfo>& conditions) {
    for (auto leftIndex : left.conditions) {
        for (auto rightIndex : right.conditions) {
            if (areMutuallyExclusive(conditions[leftIndex], conditions[rightIndex]))
                return true;
        }
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        std::unordered_map<const ValueSymbol*, std::vector<AssignmentInfo>> assignments;
        std::vector<ConditionInfo> conditions;
        std::vector<size_t> activeConditions;
        bool foundViolation = false;
        SourceLocation location = symbol.location;

        analyzeStatement(symbol.getBody(), assignments, conditions, activeConditions, foundViolation,
                         location);

        if (foundViolation)
            diags.add(diag::LintW415aStructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void analyzeStatement(const Statement& statement,
                          std::unordered_map<const ValueSymbol*, std::vector<AssignmentInfo>>& assignments,
                          std::vector<ConditionInfo>& conditions,
                          std::vector<size_t>& activeConditions, bool& foundViolation,
                          SourceLocation& location) {
        if (foundViolation)
            return;

        switch (statement.kind) {
            case StatementKind::List:
                for (auto* child : statement.as<StatementList>().list)
                    analyzeStatement(*child, assignments, conditions, activeConditions,
                                     foundViolation, location);
                return;
            case StatementKind::Block:
                analyzeStatement(statement.as<BlockStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::Conditional: {
                auto& conditional = statement.as<ConditionalStatement>();
                auto restore = activeConditions.size();
                for (auto& cond : conditional.conditions) {
                    if (auto info = getConditionInfo(*cond.expr)) {
                        activeConditions.push_back(conditions.size());
                        conditions.push_back(*info);
                    }
                }

                analyzeStatement(conditional.ifTrue, assignments, conditions, activeConditions,
                                 foundViolation, location);
                activeConditions.resize(restore);

                if (conditional.ifFalse) {
                    for (auto& cond : conditional.conditions) {
                        if (auto info = getConditionInfo(*cond.expr, true)) {
                            activeConditions.push_back(conditions.size());
                            conditions.push_back(*info);
                        }
                    }

                    analyzeStatement(*conditional.ifFalse, assignments, conditions,
                                     activeConditions, foundViolation, location);
                    activeConditions.resize(restore);
                }
                return;
            }
            case StatementKind::Timed:
                analyzeStatement(statement.as<TimedStatement>().stmt, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::ForLoop:
                analyzeStatement(statement.as<ForLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::RepeatLoop:
                analyzeStatement(statement.as<RepeatLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::ForeachLoop:
                analyzeStatement(statement.as<ForeachLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::WhileLoop:
                analyzeStatement(statement.as<WhileLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::DoWhileLoop:
                analyzeStatement(statement.as<DoWhileLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::ForeverLoop:
                analyzeStatement(statement.as<ForeverLoopStatement>().body, assignments, conditions,
                                 activeConditions, foundViolation, location);
                return;
            case StatementKind::ExpressionStatement:
                statement.as<ExpressionStatement>().expr.visit(makeVisitor(
                    [&](auto&, const AssignmentExpression& expr) {
                        if (foundViolation)
                            return;

                        observeAssignment(expr, assignments, conditions, activeConditions,
                                          foundViolation, location);
                    }));
                return;
            default:
                return;
        }
    }

    void observeAssignment(const AssignmentExpression& expr,
                           std::unordered_map<const ValueSymbol*, std::vector<AssignmentInfo>>& assignments,
                           const std::vector<ConditionInfo>& conditions,
                           const std::vector<size_t>& activeConditions, bool& foundViolation,
                           SourceLocation& location) {
        auto* base = getBaseValueSymbol(expr.left());
        if (!base)
            return;

        AssignmentInfo current{isPartialAssignment(expr.left()),
                               isStaticLiteralAssignment(expr.right()),
                               expr.sourceRange.start(),
                               {activeConditions.begin(), activeConditions.end()}};

        auto& history = assignments[base];
        for (auto& previous : history) {
            bool allowedInit = previous.staticLiteral && !previous.partial && !current.partial &&
                               !current.staticLiteral && previous.conditions.empty();
            if (allowedInit)
                continue;

            if (areMutuallyExclusive(previous, current, conditions))
                continue;

            foundViolation = true;
            location = previous.location;
            return;
        }

        history.push_back(std::move(current));
    }
};

} // namespace lint_w415a_structural_guideline

using namespace lint_w415a_structural_guideline;

class LintW415aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW415aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW415aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signal may be multiply assigned (beside initialization) in the same scope";
    }
    std::string name() const override { return "LintW415aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Signal may be multiply assigned (beside initialization) in the same scope";
    }
};

REGISTER(LintW415aStructuralGuideline, LintW415aStructuralGuideline, TidyKind::Style)
