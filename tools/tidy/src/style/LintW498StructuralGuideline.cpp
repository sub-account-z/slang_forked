// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/EvalContext.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <optional>
#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w498_structural_guideline {

struct BitCoverage {
    int low;
    int high;
    std::vector<bool> bits;

    explicit BitCoverage(ConstantRange range) :
        low(std::min(range.left, range.right)),
        high(std::max(range.left, range.right)),
        bits(size_t(high - low + 1), false) {}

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

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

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

struct ReadVisitor : ASTVisitor<ReadVisitor, true, true, false, true> {
    std::unordered_map<const ValueSymbol*, BitCoverage>& coverage;
    std::unordered_set<const ValueSymbol*> seenReads;
    bool inLhs = false;

    explicit ReadVisitor(std::unordered_map<const ValueSymbol*, BitCoverage>& coverage) :
        coverage(coverage) {}

    void handle(const AssignmentExpression& expr) {
        auto previous = inLhs;
        inLhs = true;
        expr.left().visit(*this);
        inLhs = false;
        expr.right().visit(*this);
        inLhs = previous;
    }

    void handle(const NamedValueExpression& expr) {
        if (inLhs)
            return;

        if (expr.symbol.getType().hasFixedRange() && expr.symbol.getType().getBitWidth() > 1)
            seenReads.emplace(&expr.symbol);

        auto it = coverage.find(&expr.symbol);
        if (it != coverage.end()) {
            it->second.setAll();
        }
    }

    void handle(const ElementSelectExpression& expr) {
        if (!inLhs) {
            auto* base = getBaseValueSymbol(expr);
            if (base) {
                if (base->getType().hasFixedRange() && base->getType().getBitWidth() > 1)
                    seenReads.emplace(base);

                auto it = coverage.find(base);
                if (it != coverage.end()) {
                    if (auto range = getSelectedRange(expr))
                        it->second.setRange(range->left, range->right);
                    else
                        it->second.setAll();
                }
            }
        }

        expr.selector().visit(*this);
    }

    void handle(const RangeSelectExpression& expr) {
        if (!inLhs) {
            auto* base = getBaseValueSymbol(expr);
            if (base) {
                if (base->getType().hasFixedRange() && base->getType().getBitWidth() > 1)
                    seenReads.emplace(base);

                auto it = coverage.find(base);
                if (it != coverage.end()) {
                    if (auto range = getSelectedRange(expr))
                        it->second.setRange(std::min(range->left, range->right),
                                            std::max(range->left, range->right));
                    else
                        it->second.setAll();
                }
            }
        }

        expr.left().visit(*this);
        expr.right().visit(*this);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        std::unordered_map<const ValueSymbol*, BitCoverage> coverage;
        ReadVisitor discovery(coverage);
        symbol.visit(discovery);

        for (auto* value : discovery.seenReads) {
            if (!value->getType().hasFixedRange() || value->getType().getBitWidth() <= 1)
                continue;

            coverage.try_emplace(value, BitCoverage(value->getType().getFixedRange()));
        }

        ReadVisitor visitor(coverage);
        symbol.visit(visitor);

        for (auto* value : visitor.seenReads) {
            auto it = coverage.find(value);
            if (it == coverage.end())
                continue;

            auto& bits = it->second;
            if (!bits.isComplete()) {
                diags.add(diag::LintW498StructuralGuideline, value->location);
                return;
            }
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w498_structural_guideline

using namespace lint_w498_structural_guideline;

class LintW498StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW498StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW498StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Not all bits of a bus are read";
    }
    std::string name() const override { return "LintW498StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Not all bits of a bus are read";
    }
};

REGISTER(LintW498StructuralGuideline, LintW498StructuralGuideline, TidyKind::Style)
