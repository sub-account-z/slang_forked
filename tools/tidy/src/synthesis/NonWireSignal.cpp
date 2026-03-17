// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/NetType.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace non_wire_signal {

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

static bool isNonWireNetKind(NetType::NetKind kind) {
    switch (kind) {
        case NetType::WAnd:
        case NetType::WOr:
        case NetType::Tri:
        case NetType::TriAnd:
        case NetType::TriOr:
        case NetType::Tri0:
        case NetType::Tri1:
        case NetType::TriReg:
        case NetType::Supply0:
        case NetType::Supply1:
        case NetType::UserDefined:
            return true;
        default:
            return false;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isNonWireNetKind(symbol.netType.netKind))
            diags.add(diag::NonWireSignal, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace non_wire_signal

using namespace non_wire_signal;

class NonWireSignal : public TidyCheck {
public:
    [[maybe_unused]] explicit NonWireSignal(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NonWireSignal; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The signal used in a design should preferably be a wire net";
    }
    std::string name() const override { return "NonWireSignal"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The signal used in a design should preferably be a wire net";
    }
};

REGISTER(NonWireSignal, NonWireSignal, TidyKind::Synthesis)
