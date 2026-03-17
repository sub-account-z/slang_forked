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
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/ast/types/NetType.h"
#include "slang/numeric/SVInt.h"

#include <algorithm>
#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace lint_w415_tristate_usage {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool containsHighImpedance(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], logic_t::z))
            return true;
    }

    return false;
}

static bool isTristateNet(const NetSymbol& symbol) {
    switch (symbol.netType.netKind) {
        case NetType::Tri:
        case NetType::Tri0:
        case NetType::Tri1:
        case NetType::TriReg:
        case NetType::TriAnd:
        case NetType::TriOr:
            return true;
        default:
            return false;
    }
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
        return containsHighImpedance(expr.as<IntegerLiteral>().getValue());

    if (expr.kind == ExpressionKind::UnbasedUnsizedIntegerLiteral)
        return exactlyEqual(expr.as<UnbasedUnsizedIntegerLiteral>().getLiteralValue(), logic_t::z);

    auto text = extractLiteralDigits(getExpressionText(sourceManager, expr.sourceRange));
    return std::any_of(text.begin(), text.end(), [](char ch) { return ch == 'z'; });
}

static bool expressionCanDriveZ(const Expression& expr, const SourceManager& sourceManager) {
    if (!hasUsableType(expr))
        return false;

    auto& unwrapped = expr.unwrapImplicitConversions();

    switch (unwrapped.kind) {
        case ExpressionKind::IntegerLiteral:
        case ExpressionKind::UnbasedUnsizedIntegerLiteral:
            return containsZLiteral(unwrapped, sourceManager);
        case ExpressionKind::Conversion:
            return expressionCanDriveZ(unwrapped.as<ConversionExpression>().operand(), sourceManager);
        case ExpressionKind::UnaryOp:
            return expressionCanDriveZ(unwrapped.as<UnaryExpression>().operand(), sourceManager);
        case ExpressionKind::BinaryOp: {
            auto& binary = unwrapped.as<BinaryExpression>();
            return expressionCanDriveZ(binary.left(), sourceManager) ||
                   expressionCanDriveZ(binary.right(), sourceManager);
        }
        case ExpressionKind::ConditionalOp: {
            auto& conditional = unwrapped.as<ConditionalExpression>();
            return expressionCanDriveZ(conditional.left(), sourceManager) ||
                   expressionCanDriveZ(conditional.right(), sourceManager);
        }
        case ExpressionKind::Concatenation:
            for (auto operand : unwrapped.as<ConcatenationExpression>().operands()) {
                if (expressionCanDriveZ(*operand, sourceManager))
                    return true;
            }
            return false;
        case ExpressionKind::Replication:
            return expressionCanDriveZ(unwrapped.as<ReplicationExpression>().concat(), sourceManager);
        default:
            return false;
    }
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (!hasUsableType(expr))
        return nullptr;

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

static bool isAllowedTristateTarget(const ValueSymbol& symbol) {
    if (auto* net = symbol.as_if<NetSymbol>())
        return isTristateNet(*net);

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        visitDefault(symbol);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isTristateNet(symbol))
            diags.add(diag::LintW415TristateUsage, symbol.location);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* lhs = getBaseValueSymbol(assignment->left());
        if (!lhs || isAllowedTristateTarget(*lhs))
            return;

        if (expressionCanDriveZ(assignment->right(), *sourceManager))
            diags.add(diag::LintW415TristateUsage, symbol.location);
    }
};

} // namespace lint_w415_tristate_usage

using namespace lint_w415_tristate_usage;

class LintW415TristateUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW415TristateUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW415TristateUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Variable/signal that does not infer a tristate and has multiple simultaneous drivers";
    }
    std::string name() const override { return "LintW415TristateUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Variable/signal that does not infer a tristate and has multiple simultaneous drivers";
    }
};

REGISTER(LintW415TristateUsage, LintW415TristateUsage, TidyKind::Synthesis)
