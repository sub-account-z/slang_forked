// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_map>

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w88_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    return nullptr;
}

static std::optional<int32_t> getConstantIndex(const Expression& expr) {
    if (expr.kind != ExpressionKind::IntegerLiteral)
        return std::nullopt;

    auto value = expr.as<IntegerLiteral>().getValue().as<int32_t>();
    if (!value)
        return std::nullopt;

    return *value;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    struct MemoryAssignInfo {
        uint64_t elementCount = 0;
        bool hasNonStaticIndex = false;
        bool assignsWholeMemory = false;
        std::unordered_set<int32_t> assignedIndices;
        SourceLocation location;
    };

    std::vector<std::unordered_map<const ValueSymbol*, MemoryAssignInfo>> memoryAssignments;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (memoryAssignments.empty())
            return;

        auto noteMemory = [&](const ValueSymbol* base, SourceLocation location,
                              std::optional<int32_t> index) {
            if (!base)
                return;

            auto& canonical = base->getType().getCanonicalType();
            if (canonical.kind != SymbolKind::FixedSizeUnpackedArrayType)
                return;

            auto& unpacked = canonical.as<FixedSizeUnpackedArrayType>();
            auto& info = memoryAssignments.back()[base];
            info.elementCount = unpacked.range.width();
            if (!info.location.valid())
                info.location = location;

            if (!index) {
                info.hasNonStaticIndex = true;
                return;
            }

            info.assignedIndices.insert(*index);
        };

        auto& lhs = expr.left();
        if (auto* select = lhs.as_if<ElementSelectExpression>()) {
            noteMemory(getBaseValueSymbol(select->value()), expr.sourceRange.start(),
                       getConstantIndex(select->selector()));
            return;
        }

        auto* base = getBaseValueSymbol(lhs);
        if (!base)
            return;

        auto& canonical = base->getType().getCanonicalType();
        if (canonical.kind != SymbolKind::FixedSizeUnpackedArrayType)
            return;

        auto& unpacked = canonical.as<FixedSizeUnpackedArrayType>();
        auto& info = memoryAssignments.back()[base];
        info.elementCount = unpacked.range.width();
        info.assignsWholeMemory = true;
        if (!info.location.valid())
            info.location = expr.sourceRange.start();
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        memoryAssignments.emplace_back();
        visitDefault(symbol);

        for (auto& [memory, info] : memoryAssignments.back()) {
            if (info.elementCount <= 1 || info.assignsWholeMemory || info.hasNonStaticIndex)
                continue;

            if (!info.assignedIndices.empty() && info.assignedIndices.size() < info.elementCount) {
                diags.add(diag::LintW88StructuralGuideline, info.location);
                break;
            }
        }

        memoryAssignments.pop_back();
    }
};

} // namespace lint_w88_structural_guideline

using namespace lint_w88_structural_guideline;

class LintW88StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW88StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW88StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "All elements of a memory are not set";
    }
    std::string name() const override { return "LintW88StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "All elements of a memory are not set";
    }
};

REGISTER(LintW88StructuralGuideline, LintW88StructuralGuideline, TidyKind::Style)
