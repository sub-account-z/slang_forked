// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/LoopStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

#include <algorithm>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace lint_w499_structural_guideline {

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

struct BitCoverage {
    int low;
    int high;
    std::vector<bool> bits;
    bitwidth_t fallbackAssignedWidth = 0;

    explicit BitCoverage(ConstantRange range) :
        low(std::min(range.left, range.right)),
        high(std::max(range.left, range.right)),
        bits(size_t(high - low + 1), false) {}

    bool operator==(const BitCoverage& other) const {
        return low == other.low && high == other.high && bits == other.bits;
    }

    void setAll() {
        std::fill(bits.begin(), bits.end(), true);
    }

    void setRange(int rangeLow, int rangeHigh) {
        rangeLow = std::max(rangeLow, low);
        rangeHigh = std::min(rangeHigh, high);
        if (rangeLow > rangeHigh)
            return;

        for (int bit = rangeLow; bit <= rangeHigh; ++bit)
            bits[size_t(bit - low)] = true;
    }

    bool isComplete() const {
        if (std::all_of(bits.begin(), bits.end(), [](bool bit) { return bit; }))
            return true;

        auto knownAssigned = bitwidth_t(std::count(bits.begin(), bits.end(), true));
        return knownAssigned + fallbackAssignedWidth >= bits.size();
    }
};

static void dedupCoverages(std::vector<BitCoverage>& coverages) {
    std::vector<BitCoverage> unique;
    for (auto& coverage : coverages) {
        if (std::find(unique.begin(), unique.end(), coverage) == unique.end())
            unique.push_back(coverage);
    }
    coverages = std::move(unique);
}

static std::optional<ConstantRange> getAssignedRange(const Expression& expr) {
    if (ElementSelectExpression::isKind(expr.kind)) {
        auto& select = expr.as<ElementSelectExpression>();
        auto* index = select.selector().getConstant();
        if (!index || !index->integer())
            return std::nullopt;

        int32_t value = int32_t(index->integer().as<int64_t>().value_or(0));
        return ConstantRange{value, value};
    }

    if (RangeSelectExpression::isKind(expr.kind)) {
        auto& select = expr.as<RangeSelectExpression>();
        auto* left = select.left().getConstant();
        auto* right = select.right().getConstant();
        if (!left || !right || !left->integer() || !right->integer())
            return std::nullopt;

        int32_t leftValue = int32_t(left->integer().as<int64_t>().value_or(0));
        int32_t rightValue = int32_t(right->integer().as<int64_t>().value_or(0));
        return ConstantRange{leftValue, rightValue};
    }

    return std::nullopt;
}

struct CoverageUpdateVisitor : ASTVisitor<CoverageUpdateVisitor, true, true, false, true> {
    const ValueSymbol& returnValue;
    BitCoverage& coverage;

    CoverageUpdateVisitor(const ValueSymbol& returnValue, BitCoverage& coverage) :
        returnValue(returnValue), coverage(coverage) {}

    void handle(const AssignmentExpression& expr) {
        auto* base = getBaseValueSymbol(expr.left());
        if (base != &returnValue)
            return;

        if (ValueExpressionBase::isKind(expr.left().kind)) {
            coverage.setAll();
            return;
        }

        coverage.fallbackAssignedWidth += expr.left().type->getBitWidth();
        if (auto range = getAssignedRange(expr.left())) {
            coverage.setRange(std::min(range->left, range->right),
                              std::max(range->left, range->right));
        }
    }
};

struct FlowResult {
    std::vector<BitCoverage> live;
    std::vector<BitCoverage> exits;
};

static FlowResult analyzeStatement(const Statement& statement,
                                   const std::vector<BitCoverage>& input,
                                   const ValueSymbol& returnValue) {
    FlowResult result;

    switch (statement.kind) {
        case StatementKind::List: {
            result.live = input;
            for (auto* child : statement.as<StatementList>().list) {
                auto childResult = analyzeStatement(*child, result.live, returnValue);
                result.exits.insert(result.exits.end(), childResult.exits.begin(),
                                    childResult.exits.end());
                result.live = std::move(childResult.live);
            }
            break;
        }
        case StatementKind::Block:
            return analyzeStatement(statement.as<BlockStatement>().body, input, returnValue);
        case StatementKind::ExpressionStatement: {
            result.live = input;
            for (auto& coverage : result.live) {
                CoverageUpdateVisitor visitor(returnValue, coverage);
                statement.as<ExpressionStatement>().expr.visit(visitor);
            }
            break;
        }
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            auto trueResult = analyzeStatement(conditional.ifTrue, input, returnValue);

            FlowResult falseResult;
            if (conditional.ifFalse)
                falseResult = analyzeStatement(*conditional.ifFalse, input, returnValue);
            else
                falseResult.live = input;

            result.live = trueResult.live;
            result.live.insert(result.live.end(), falseResult.live.begin(), falseResult.live.end());
            result.exits = trueResult.exits;
            result.exits.insert(result.exits.end(), falseResult.exits.begin(), falseResult.exits.end());
            break;
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            for (auto& item : caseStmt.items) {
                auto itemResult = analyzeStatement(*item.stmt, input, returnValue);
                result.live.insert(result.live.end(), itemResult.live.begin(), itemResult.live.end());
                result.exits.insert(result.exits.end(), itemResult.exits.begin(), itemResult.exits.end());
            }
            if (caseStmt.defaultCase) {
                auto defaultResult = analyzeStatement(*caseStmt.defaultCase, input, returnValue);
                result.live.insert(result.live.end(), defaultResult.live.begin(), defaultResult.live.end());
                result.exits.insert(result.exits.end(), defaultResult.exits.begin(), defaultResult.exits.end());
            }
            else {
                result.live.insert(result.live.end(), input.begin(), input.end());
            }
            break;
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            for (auto& item : caseStmt.items) {
                auto itemResult = analyzeStatement(*item.stmt, input, returnValue);
                result.live.insert(result.live.end(), itemResult.live.begin(), itemResult.live.end());
                result.exits.insert(result.exits.end(), itemResult.exits.begin(), itemResult.exits.end());
            }
            if (caseStmt.defaultCase) {
                auto defaultResult = analyzeStatement(*caseStmt.defaultCase, input, returnValue);
                result.live.insert(result.live.end(), defaultResult.live.begin(), defaultResult.live.end());
                result.exits.insert(result.exits.end(), defaultResult.exits.begin(), defaultResult.exits.end());
            }
            else {
                result.live.insert(result.live.end(), input.begin(), input.end());
            }
            break;
        }
        case StatementKind::Timed:
            return analyzeStatement(statement.as<TimedStatement>().stmt, input, returnValue);
        case StatementKind::Return: {
            result.exits = input;
            auto& returnStmt = statement.as<ReturnStatement>();
            if (returnStmt.expr) {
                for (auto& coverage : result.exits)
                    coverage.setAll();
            }
            break;
        }
        default:
            result.live = input;
            break;
    }

    dedupCoverages(result.live);
    dedupCoverages(result.exits);
    return result;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function || !symbol.returnValVar)
            return;

        auto& returnValue = *symbol.returnValVar;
        if (!returnValue.getType().hasFixedRange())
            return;

        std::vector<BitCoverage> initial;
        initial.emplace_back(returnValue.getType().getFixedRange());

        auto result = analyzeStatement(symbol.getBody(), initial, returnValue);
        auto finalPaths = result.exits;
        finalPaths.insert(finalPaths.end(), result.live.begin(), result.live.end());
        dedupCoverages(finalPaths);

        if (finalPaths.empty()) {
            diags.add(diag::LintW499StructuralGuideline, returnValue.location);
            return;
        }

        for (auto& coverage : finalPaths) {
            if (!coverage.isComplete()) {
                diags.add(diag::LintW499StructuralGuideline, returnValue.location);
                return;
            }
        }
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w499_structural_guideline

using namespace lint_w499_structural_guideline;

class LintW499StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW499StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW499StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Not all bits of a function are set in the function";
    }
    std::string name() const override { return "LintW499StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Not all bits of a function are set in the function";
    }
};

REGISTER(LintW499StructuralGuideline, LintW499StructuralGuideline, TidyKind::Style)
