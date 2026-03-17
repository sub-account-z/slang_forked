// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace part_select_range_validity {

static std::optional<int32_t> getLiteralInt(const Expression& expr) {
    if (auto* constant = expr.getConstant(); constant && constant->isInteger())
        return constant->integer().as<int32_t>();

    auto& unwrapped = expr.unwrapImplicitConversions();
    if (unwrapped.kind != ExpressionKind::IntegerLiteral)
        return std::nullopt;

    return unwrapped.as<IntegerLiteral>().getValue().as<int32_t>();
}

static std::optional<int32_t> getSyntaxLiteralInt(const ExpressionSyntax& expr) {
    if (expr.kind == SyntaxKind::IntegerLiteralExpression)
        return expr.as<LiteralExpressionSyntax>().literal.intValue().as<int32_t>();

    if (expr.kind != SyntaxKind::IntegerVectorExpression)
        return std::nullopt;

    return expr.as<IntegerVectorExpressionSyntax>().value.intValue().as<int32_t>();
}

struct DeclRangeCollector : public TidyVisitor, ASTVisitor<DeclRangeCollector, true, true, false, true> {
    std::unordered_map<std::string, ConstantRange> ranges;

    explicit DeclRangeCollector(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        if (symbol.getType().hasFixedRange())
            ranges.emplace(std::string(symbol.name), symbol.getType().getFixedRange());
    }

    void handle(const PortSymbol& symbol) {
        if (symbol.getType().hasFixedRange())
            ranges.emplace(std::string(symbol.name), symbol.getType().getFixedRange());
    }
};

struct RangeSelectSyntaxVisitor : SyntaxVisitor<RangeSelectSyntaxVisitor> {
    const std::unordered_map<std::string, ConstantRange>& ranges;
    std::optional<SourceLocation> violation;

    explicit RangeSelectSyntaxVisitor(const std::unordered_map<std::string, ConstantRange>& ranges) :
        ranges(ranges) {}

    void inspect(const RangeSelectSyntax& rangeSelect, const ExpressionSyntax* leftExpr,
                 SourceLocation location) {
        if (violation)
            return;

        auto left = getSyntaxLiteralInt(*rangeSelect.left);
        auto right = getSyntaxLiteralInt(*rangeSelect.right);
        auto rangeText = std::string(rangeSelect.range.rawText());
        bool isIndexed = rangeText.find("+:") != std::string::npos ||
                         rangeText.find("-:") != std::string::npos;

        if (!isIndexed && left && right && *left < *right) {
            violation = location;
            return;
        }

        if (!leftExpr || leftExpr->kind != SyntaxKind::IdentifierName)
            return;

        auto name = std::string(leftExpr->as<IdentifierNameSyntax>().identifier.valueText());
        auto it = ranges.find(name);
        if (it == ranges.end()) {
            return;
        }

        auto& declaredRange = it->second;
        if (!right)
            return;

        if (!isIndexed) {
            if (!left)
                return;

            auto minDecl = declaredRange.lower();
            auto maxDecl = declaredRange.upper();
            bool outOfBounds = *left < minDecl || *left > maxDecl ||
                               *right < minDecl || *right > maxDecl;
            bool wrongDirection = declaredRange.isLittleEndian() ? (*left < *right)
                                                                 : (*left > *right);
            if (outOfBounds || wrongDirection)
                violation = location;
            return;
        }

        if (*right <= 0 || uint64_t(*right) > declaredRange.fullWidth()) {
            violation = location;
            return;
        }

        if (!left)
            return;

        if (auto indexedRange = ConstantRange::getIndexedRange(
                *left, *right, declaredRange.isLittleEndian(),
                rangeText.find("+:") != std::string::npos);
            !indexedRange || !declaredRange.contains(*indexedRange)) {
            violation = location;
        }
    }

    void handle(const ElementSelectExpressionSyntax& syntax) {
        auto& selector = *syntax.select->selector;
        if (!RangeSelectSyntax::isKind(selector.kind)) {
            visitDefault(syntax);
            return;
        }

        inspect(selector.as<RangeSelectSyntax>(), syntax.left, syntax.sourceRange().start());

        visitDefault(syntax);
    }

    void handle(const RangeSelectSyntax& syntax) {
        if (violation)
            return;

        const ExpressionSyntax* leftExpr = nullptr;
        for (auto* node = syntax.parent; node; node = node->parent) {
            if (auto* expr = node->as_if<ElementSelectExpressionSyntax>()) {
                leftExpr = expr->left;
                break;
            }
        }

        if (!leftExpr)
            return;

        inspect(syntax, leftExpr, syntax.sourceRange().start());
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const RangeSelectExpression& expr) {
        const auto& valueType = expr.value().type->getCanonicalType();
        if (!valueType.hasFixedRange())
            return;

        auto declaredRange = valueType.getFixedRange();
        auto left = getLiteralInt(expr.left());
        auto right = getLiteralInt(expr.right());

        if (!right)
            return;

        if (expr.getSelectionKind() == RangeSelectionKind::Simple) {
            if (!left)
                return;

            auto minDecl = declaredRange.lower();
            auto maxDecl = declaredRange.upper();
            bool outOfBounds = *left < minDecl || *left > maxDecl ||
                               *right < minDecl || *right > maxDecl;
            bool wrongDirection = declaredRange.isLittleEndian() ? (*left < *right)
                                                                 : (*left > *right);
            if (outOfBounds || wrongDirection) {
                diags.add(diag::PartSelectRangeValidity, expr.sourceRange.start());
            }
            return;
        }

        if (*right <= 0 || uint64_t(*right) > declaredRange.fullWidth()) {
            diags.add(diag::PartSelectRangeValidity, expr.sourceRange.start());
            return;
        }

        if (!left)
            return;

        if (auto indexedRange = ConstantRange::getIndexedRange(
                *left, *right, declaredRange.isLittleEndian(),
                expr.getSelectionKind() == RangeSelectionKind::IndexedUp);
            !indexedRange || !declaredRange.contains(*indexedRange)) {
            diags.add(diag::PartSelectRangeValidity, expr.sourceRange.start());
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace part_select_range_validity

using namespace part_select_range_validity;

class PartSelectRangeValidity : public TidyCheck {
public:
    [[maybe_unused]] explicit PartSelectRangeValidity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        DeclRangeCollector collector(diagnostics);
        root.visit(collector);

        RangeSelectSyntaxVisitor syntaxVisitor(collector.ranges);
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (!syntaxTree)
                continue;

            syntaxTree->root().visit(syntaxVisitor);
            if (syntaxVisitor.violation) {
                diagnostics.add(diag::PartSelectRangeValidity, *syntaxVisitor.violation);
                return false;
            }
        }

        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::PartSelectRangeValidity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Vector part select is probably wrongly written, use '+:' instead of ':+'";
    }
    std::string name() const override { return "PartSelectRangeValidity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Vector part select is probably wrongly written, use '+:' instead of ':+'";
    }
};

REGISTER(PartSelectRangeValidity, PartSelectRangeValidity, TidyKind::Synthesis)
