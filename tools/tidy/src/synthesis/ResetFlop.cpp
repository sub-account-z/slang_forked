// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

#include <cctype>
#include <string>
#include <string_view>

using namespace slang;
using namespace slang::ast;

namespace reset_flop {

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

static bool isResetLikeName(std::string_view name) {
    std::string lowered;
    lowered.reserve(name.size());
    for (char ch : name)
        lowered.push_back(char(std::tolower(static_cast<unsigned char>(ch))));

    return lowered.starts_with("rst") || lowered.starts_with("reset") ||
           lowered.starts_with("srst") || lowered.starts_with("arst") ||
           lowered.starts_with("set");
}

static bool expressionUsesResetLikeSignal(const Expression& expr) {
    bool usesReset = false;
    expr.visit(makeVisitor(
        [&](auto&, const NamedValueExpression& value) {
            usesReset = usesReset || isResetLikeName(value.symbol.name);
        },
        [&](auto&, const ElementSelectExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value))
                usesReset = usesReset || isResetLikeName(symbol->name);
        },
        [&](auto&, const RangeSelectExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value))
                usesReset = usesReset || isResetLikeName(symbol->name);
        },
        [&](auto&, const MemberAccessExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value))
                usesReset = usesReset || isResetLikeName(symbol->name);
        }));

    return usesReset;
}

static bool bodyUsesResetCondition(const Statement& statement) {
    bool usesReset = false;
    statement.visit(makeVisitor([&](auto&, const ConditionalStatement& stmt) {
        for (auto& condition : stmt.conditions) {
            if (expressionUsesResetLikeSignal(*condition.expr)) {
                usesReset = true;
                return;
            }
        }
    }));

    if (usesReset)
        return true;

    statement.visit(makeVisitor([&](auto&, const ConditionalExpression& expr) {
        for (auto& condition : expr.conditions) {
            if (expressionUsesResetLikeSignal(*condition.expr)) {
                usesReset = true;
                return;
            }
        }
    }));

    return usesReset;
}

static bool isLegacyResettableFlop(const ProceduralBlockSymbol& symbol) {
    if (symbol.procedureKind != ProceduralBlockKind::Always)
        return false;

    auto& body = symbol.getBody();
    if (body.kind != StatementKind::Timed)
        return false;

    auto& timed = body.as<TimedStatement>();
    if (timed.timing.kind == TimingControlKind::SignalEvent)
        return timed.timing.as<SignalEventControl>().edge == EdgeKind::PosEdge &&
               bodyUsesResetCondition(timed.stmt);

    return false;
}

static void reportLegacyResettableFlop(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ResetFlop, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isLegacyResettableFlop(symbol))
            reportLegacyResettableFlop(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace reset_flop

using namespace reset_flop;

class ResetFlop : public TidyCheck {
public:
    [[maybe_unused]] explicit ResetFlop(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ResetFlop; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "All the flip-flops should have either asynchronous set/reset or synchronous set/reset";
    }
    std::string name() const override { return "ResetFlop"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "All the flip-flops should have either asynchronous set/reset or synchronous set/reset";
    }
};

REGISTER(ResetFlop, ResetFlop, TidyKind::Synthesis)
