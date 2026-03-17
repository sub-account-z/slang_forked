// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/numeric/SVInt.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_set>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace signal_assign_z {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool containsExactUnknown(const SVInt& value, logic_t target) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], target))
            return true;
    }

    return false;
}

static std::string getExpressionText(const SourceManager& sourceManager, SourceRange range) {
    auto textBuffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > textBuffer.size())
        return {};
    return std::string(textBuffer.substr(startOffset, endOffset - startOffset));
}

static std::string extractLiteralDigits(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    auto quote = text.find('\'');
    if (quote != std::string::npos) {
        auto pos = quote + 1;
        if (pos < text.size() && text[pos] == 's')
            pos++;
        if (pos < text.size())
            pos++;
        text = text.substr(pos);
    }

    text.erase(std::remove_if(text.begin(), text.end(), [](unsigned char ch) {
        return ch == '_' || std::isspace(ch);
    }), text.end());
    return text;
}

static bool containsZLiteral(const Expression& expr, const SourceManager& sourceManager) {
    if (expr.kind == ExpressionKind::IntegerLiteral)
        return containsExactUnknown(expr.as<IntegerLiteral>().getValue(), logic_t::z);

    if (expr.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral)
        return exactlyEqual(expr.as<UnbasedUnsizedIntegerLiteral>().getLiteralValue(), logic_t::z);

    auto text = extractLiteralDigits(getExpressionText(sourceManager, expr.sourceRange));
    return std::any_of(text.begin(), text.end(), [](char ch) { return ch == 'z'; });
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (!hasUsableType(expr))
        return nullptr;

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

struct ContinuousAssignInfo {
    const ValueSymbol* lhs;
    const Expression* rhs;
    SourceLocation location;
};

static bool expressionDrivesZ(const Expression& expr,
                             const SourceManager& sourceManager,
                             const std::unordered_set<const ValueSymbol*>& tainted) {
    if (!hasUsableType(expr))
        return false;

    auto& unwrapped = expr.unwrapImplicitConversions();

    switch (unwrapped.kind) {
        case ExpressionKind::IntegerLiteral:
        case ExpressionKind::UnbasedUnsizedIntegerLiteral:
            return containsZLiteral(unwrapped, sourceManager);
        case ExpressionKind::NamedValue:
            return tainted.contains(&unwrapped.as<NamedValueExpression>().symbol);
        case ExpressionKind::ElementSelect:
        case ExpressionKind::RangeSelect:
        case ExpressionKind::MemberAccess:
            if (auto* symbol = getBaseValueSymbol(unwrapped))
                return tainted.contains(symbol);
            return false;
        case ExpressionKind::Conversion: {
            auto& conversion = unwrapped.as<ConversionExpression>();
            return expressionDrivesZ(conversion.operand(), sourceManager, tainted);
        }
        case ExpressionKind::UnaryOp:
            return expressionDrivesZ(unwrapped.as<UnaryExpression>().operand(), sourceManager, tainted);
        case ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<BinaryExpression>();
            switch (binary.op) {
                case BinaryOperator::Equality:
                case BinaryOperator::Inequality:
                case BinaryOperator::CaseEquality:
                case BinaryOperator::CaseInequality:
                case BinaryOperator::WildcardEquality:
                case BinaryOperator::WildcardInequality:
                case BinaryOperator::LessThan:
                case BinaryOperator::LessThanEqual:
                case BinaryOperator::GreaterThan:
                case BinaryOperator::GreaterThanEqual:
                    return false;
                default:
                    return expressionDrivesZ(binary.left(), sourceManager, tainted) ||
                           expressionDrivesZ(binary.right(), sourceManager, tainted);
            }
        }
        case ExpressionKind::ConditionalOp: {
            auto& conditional = unwrapped.as<ConditionalExpression>();
            return expressionDrivesZ(conditional.left(), sourceManager, tainted) ||
                   expressionDrivesZ(conditional.right(), sourceManager, tainted);
        }
        case ExpressionKind::Concatenation:
            for (auto operand : unwrapped.as<ConcatenationExpression>().operands()) {
                if (expressionDrivesZ(*operand, sourceManager, tainted))
                    return true;
            }
            return false;
        case ExpressionKind::Replication: {
            auto& replication = unwrapped.as<ReplicationExpression>();
            return expressionDrivesZ(replication.concat(), sourceManager, tainted);
        }
        default:
            return containsZLiteral(unwrapped, sourceManager);
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::vector<ContinuousAssignInfo> assignments;
    std::vector<const InstanceSymbol*> instances;
    std::unordered_set<SourceLocation> diaggedLocations;

    void finalize() {
        std::unordered_set<const ValueSymbol*> tainted;
        bool changed = true;
        while (changed) {
            changed = false;
            for (auto& info : assignments) {
                if (tainted.contains(info.lhs))
                    continue;

                if (expressionDrivesZ(*info.rhs, *sourceManager, tainted)) {
                    tainted.emplace(info.lhs);
                    changed = true;
                }
            }
        }

        for (auto& info : assignments) {
            if (!tainted.contains(info.lhs))
                continue;
            if (diaggedLocations.emplace(info.location).second)
                diags.add(diag::SignalAssignZ, info.location);
        }

        for (auto* instance : instances) {
            for (auto* conn : instance->getPortConnections()) {
                if (!conn || conn->port.kind != SymbolKind::Port)
                    continue;

                auto& port = conn->port.as<PortSymbol>();
                if (port.direction != ArgumentDirection::In)
                    continue;

                auto* expr = conn->getExpression();
                if (!expr || !hasUsableType(*expr))
                    continue;

                if (!expressionDrivesZ(*expr, *sourceManager, tainted))
                    continue;

                auto location = getExpressionSourceLocation(*expr).value_or(instance->location);
                if (diaggedLocations.emplace(location).second)
                    diags.add(diag::SignalAssignZ, location);
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& assign : symbol.membersOfType<ContinuousAssignSymbol>()) {
            auto* expr = assign.getAssignment().as_if<AssignmentExpression>();
            if (!expr)
                continue;

            if (!hasUsableType(expr->left()) || !hasUsableType(expr->right()))
                continue;

            if (auto* lhs = getBaseValueSymbol(expr->left())) {
                auto location = getExpressionSourceLocation(expr->left()).value_or(assign.location);
                assignments.push_back({lhs, &expr->right(), location});
            }
        }

        for (auto& block : symbol.membersOfType<ProceduralBlockSymbol>()) {
            block.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
                if (!hasUsableType(expr.left()) || !hasUsableType(expr.right()))
                    return;

                if (auto* lhs = getBaseValueSymbol(expr.left())) {
                    auto location =
                        getExpressionSourceLocation(expr.left()).value_or(expr.sourceRange.start());
                    assignments.push_back({lhs, &expr.right(), location});
                }
            }));
        }

        for (auto& instance : symbol.membersOfType<InstanceSymbol>())
            instances.push_back(&instance);

        visitDefault(symbol);
    }
};

} // namespace signal_assign_z

using namespace signal_assign_z;

class SignalAssignZ : public TidyCheck {
public:
    [[maybe_unused]] explicit SignalAssignZ(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SignalAssignZ; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signal driven by Z";
    }
    std::string name() const override { return "SignalAssignZ"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Signal driven by Z";
    }
};

REGISTER(SignalAssignZ, SignalAssignZ, TidyKind::Synthesis)
