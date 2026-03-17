// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/EvalContext.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <optional>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w497_structural_guideline {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

struct BitCoverage {
    int low;
    int high;
    std::vector<bool> bits;

    explicit BitCoverage(ConstantRange range) :
        low(std::min(range.left, range.right)),
        high(std::max(range.left, range.right)),
        bits(size_t(high - low + 1), false) {}

    BitCoverage() : low(0), high(-1), bits() {}

    void setAll() { std::fill(bits.begin(), bits.end(), true); }

    void setRange(int rangeLow, int rangeHigh) {
        rangeLow = std::max(rangeLow, low);
        rangeHigh = std::min(rangeHigh, high);
        for (int bit = rangeLow; bit <= rangeHigh; ++bit)
            bits[size_t(bit - low)] = true;
    }

    bool isComplete() const {
        return std::all_of(bits.begin(), bits.end(), [](bool bit) { return bit; });
    }
};

using CoverageMap = std::unordered_map<const ValueSymbol*, BitCoverage>;

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (!hasUsableType(expr))
        return nullptr;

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

static std::optional<ConstantRange> getSelectedRange(const Expression& expr) {
    if (!hasUsableType(expr))
        return std::nullopt;

    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ElementSelectExpression::isKind(unwrapped.kind)) {
        auto& select = unwrapped.as<ElementSelectExpression>();
        auto* index = select.selector().getConstant();
        if (!index || !index->integer())
            return std::nullopt;

        int32_t value = int32_t(index->integer().as<int64_t>().value_or(0));
        return ConstantRange{value, value};
    }

    if (RangeSelectExpression::isKind(unwrapped.kind)) {
        auto& select = unwrapped.as<RangeSelectExpression>();
        auto* base = getBaseValueSymbol(select.value());
        if (!base)
            return std::nullopt;

        EvalContext evalCtx(*base);
        if (!select.isConstantSelect(evalCtx))
            return std::nullopt;

        return select.evalRange(evalCtx, nullptr, false);
    }

    return std::nullopt;
}

static CoverageMap intersectCoverage(const CoverageMap& left, const CoverageMap& right) {
    CoverageMap result;
    for (auto& [value, coverage] : left) {
        auto it = right.find(value);
        if (it == right.end())
            continue;

        BitCoverage merged = coverage;
        for (size_t index = 0; index < merged.bits.size(); ++index)
            merged.bits[index] = merged.bits[index] && it->second.bits[index];
        result.emplace(value, std::move(merged));
    }
    return result;
}

static void unionCoverage(CoverageMap& target, const CoverageMap& source) {
    for (auto& [value, coverage] : source) {
        auto it = target.find(value);
        if (it == target.end())
            continue;

        for (size_t index = 0; index < it->second.bits.size(); ++index)
            it->second.bits[index] = it->second.bits[index] || coverage.bits[index];
    }
}

static void noteAssignment(const Expression& expr, CoverageMap& coverage) {
    auto* base = getBaseValueSymbol(expr);
    if (!base)
        return;

    auto it = coverage.find(base);
    if (it == coverage.end())
        return;

    if (!hasUsableType(expr))
        return;

    auto& unwrapped = expr.unwrapImplicitConversions();
    if (ValueExpressionBase::isKind(unwrapped.kind)) {
        it->second.setAll();
        return;
    }

    if (auto range = getSelectedRange(unwrapped)) {
        it->second.setRange(std::min(range->left, range->right),
                            std::max(range->left, range->right));
    }
    else {
        it->second.setAll();
    }
}

static CoverageMap analyzeStatement(const Statement& statement, const CoverageMap& input) {
    switch (statement.kind) {
        case StatementKind::List: {
            CoverageMap current = input;
            for (auto* child : statement.as<StatementList>().list)
                current = analyzeStatement(*child, current);
            return current;
        }
        case StatementKind::Block:
            return analyzeStatement(statement.as<BlockStatement>().body, input);
        case StatementKind::ExpressionStatement: {
            CoverageMap current = input;
            statement.as<ExpressionStatement>().expr.visit(makeVisitor(
                [&](auto&, const AssignmentExpression& expr) { noteAssignment(expr.left(), current); }));
            return current;
        }
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            auto trueCoverage = analyzeStatement(conditional.ifTrue, input);
            auto falseCoverage = conditional.ifFalse ?
                                     analyzeStatement(*conditional.ifFalse, input) :
                                     input;
            return intersectCoverage(trueCoverage, falseCoverage);
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            std::optional<CoverageMap> merged;
            for (auto& item : caseStmt.items) {
                auto itemCoverage = analyzeStatement(*item.stmt, input);
                merged = merged ? intersectCoverage(*merged, itemCoverage) : itemCoverage;
            }

            if (caseStmt.defaultCase) {
                auto defaultCoverage = analyzeStatement(*caseStmt.defaultCase, input);
                merged = merged ? intersectCoverage(*merged, defaultCoverage) : defaultCoverage;
            }
            else {
                merged = merged ? intersectCoverage(*merged, input) : input;
            }

            return merged.value_or(input);
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            std::optional<CoverageMap> merged;
            for (auto& item : caseStmt.items) {
                auto itemCoverage = analyzeStatement(*item.stmt, input);
                merged = merged ? intersectCoverage(*merged, itemCoverage) : itemCoverage;
            }

            if (caseStmt.defaultCase) {
                auto defaultCoverage = analyzeStatement(*caseStmt.defaultCase, input);
                merged = merged ? intersectCoverage(*merged, defaultCoverage) : defaultCoverage;
            }
            else {
                merged = merged ? intersectCoverage(*merged, input) : input;
            }

            return merged.value_or(input);
        }
        case StatementKind::Timed:
            return analyzeStatement(statement.as<TimedStatement>().stmt, input);
        default:
            return input;
    }
}

static void exemptSequentialAssignments(const Statement& statement, CoverageMap& coverage) {
    switch (statement.kind) {
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list)
                exemptSequentialAssignments(*child, coverage);
            return;
        case StatementKind::Block:
            exemptSequentialAssignments(statement.as<BlockStatement>().body, coverage);
            return;
        case StatementKind::ExpressionStatement:
            statement.as<ExpressionStatement>().expr.visit(makeVisitor(
                [&](auto&, const AssignmentExpression& expr) {
                    auto* base = getBaseValueSymbol(expr.left());
                    if (!base)
                        return;

                    auto it = coverage.find(base);
                    if (it != coverage.end())
                        it->second.setAll();
                }));
            return;
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            exemptSequentialAssignments(conditional.ifTrue, coverage);
            if (conditional.ifFalse)
                exemptSequentialAssignments(*conditional.ifFalse, coverage);
            return;
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            for (auto& item : caseStmt.items)
                exemptSequentialAssignments(*item.stmt, coverage);
            if (caseStmt.defaultCase)
                exemptSequentialAssignments(*caseStmt.defaultCase, coverage);
            return;
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            for (auto& item : caseStmt.items)
                exemptSequentialAssignments(*item.stmt, coverage);
            if (caseStmt.defaultCase)
                exemptSequentialAssignments(*caseStmt.defaultCase, coverage);
            return;
        }
        case StatementKind::Timed:
            exemptSequentialAssignments(statement.as<TimedStatement>().stmt, coverage);
            return;
        default:
            return;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        CoverageMap coverage;
        for (auto& member : symbol.members()) {
            if (member.kind != SymbolKind::Variable && member.kind != SymbolKind::Net)
                continue;

            auto& value = member.as<ValueSymbol>();
            if (!value.getType().hasFixedRange() || value.getType().getBitWidth() <= 1)
                continue;

            auto [it, inserted] = coverage.emplace(&value, BitCoverage(value.getType().getFixedRange()));
            if (!inserted)
                continue;

            if (member.kind == SymbolKind::FormalArgument) {
                auto direction = member.as<FormalArgumentSymbol>().direction;
                if (direction == ArgumentDirection::In || direction == ArgumentDirection::InOut)
                    it->second.setAll();
            }
        }

        for (auto* portMember : symbol.getPortList()) {
            if (!portMember || portMember->kind != SymbolKind::Port)
                continue;

            auto& port = portMember->as<PortSymbol>();
            if (port.direction != ArgumentDirection::In &&
                port.direction != ArgumentDirection::InOut) {
                continue;
            }

            auto* internalValue = port.internalSymbol ? port.internalSymbol->as_if<ValueSymbol>() : nullptr;
            if (!internalValue)
                continue;

            auto it = coverage.find(internalValue);
            if (it != coverage.end())
                it->second.setAll();
        }

        for (auto& assign : symbol.membersOfType<ContinuousAssignSymbol>()) {
            auto* assignment = assign.getAssignment().as_if<AssignmentExpression>();
            if (!assignment)
                continue;

            noteAssignment(assignment->left(), coverage);
        }

        for (auto& block : symbol.membersOfType<ProceduralBlockSymbol>()) {
            if (block.procedureKind == ProceduralBlockKind::AlwaysFF) {
                exemptSequentialAssignments(block.getBody(), coverage);
                continue;
            }

            CoverageMap initial;
            for (auto& [value, bits] : coverage)
                initial.emplace(value, BitCoverage(value->getType().getFixedRange()));

            auto blockCoverage = analyzeStatement(block.getBody(), initial);
            unionCoverage(coverage, blockCoverage);
        }

        for (auto& instance : symbol.membersOfType<InstanceSymbol>()) {
            if (!instance.isModule())
                continue;

            for (auto* connection : instance.getPortConnections()) {
                if (!connection || connection->port.kind != SymbolKind::Port)
                    continue;

                auto& port = connection->port.as<PortSymbol>();
                if (port.direction != ArgumentDirection::Out &&
                    port.direction != ArgumentDirection::InOut) {
                    continue;
                }

                auto* expr = connection->getExpression();
                if (!expr)
                    continue;

                auto* base = getBaseValueSymbol(*expr);
                if (!base)
                    continue;

                auto it = coverage.find(base);
                if (it != coverage.end())
                    it->second.setAll();
            }
        }

        for (auto& [value, bits] : coverage) {
            if (!bits.isComplete()) {
                diags.add(diag::LintW497StructuralGuideline, value->location);
                return;
            }
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w497_structural_guideline

using namespace lint_w497_structural_guideline;

class LintW497StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW497StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW497StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Not all bits of a bus are set";
    }
    std::string name() const override { return "LintW497StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Not all bits of a bus are set";
    }
};

REGISTER(LintW497StructuralGuideline, LintW497StructuralGuideline, TidyKind::Style)
