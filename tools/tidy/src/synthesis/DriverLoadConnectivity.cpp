// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace driver_load_connectivity {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (AssignmentExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<AssignmentExpression>().left());

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isExternallyDrivenPort(const ValueSymbol& symbol) {
    auto* port = symbol.as_if<PortSymbol>();
    return port && port->direction == ArgumentDirection::In;
}

struct DrivenSymbolCollector : public TidyVisitor,
                              ASTVisitor<DrivenSymbolCollector, true, true, false, true> {
    std::unordered_set<const ValueSymbol*> drivenSymbols;

    explicit DrivenSymbolCollector(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PortSymbol& symbol) {
        if (symbol.direction != ArgumentDirection::In && symbol.direction != ArgumentDirection::InOut)
            return;

        if (symbol.internalSymbol) {
            if (auto* value = symbol.internalSymbol->as_if<ValueSymbol>())
                drivenSymbols.emplace(value);
        }
    }

    void handle(const AssignmentExpression& expr) {
        if (auto* value = getBaseValueSymbol(expr.left()))
            drivenSymbols.emplace(value);

        visitDefault(expr);
    }

    void handle(const InstanceBodySymbol& symbol) {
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

                if (auto* value = getBaseValueSymbol(*expr))
                    drivenSymbols.emplace(value);
            }
        }

        visitDefault(symbol);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    const std::unordered_set<const ValueSymbol*>& drivenSymbols;

    MainVisitor(Diagnostics& diagnostics,
                const std::unordered_set<const ValueSymbol*>& drivenSymbols) :
        TidyVisitor(diagnostics), drivenSymbols(drivenSymbols) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& instance : symbol.membersOfType<InstanceSymbol>()) {
            if (!instance.isModule())
                continue;

            for (auto* connection : instance.getPortConnections()) {
                if (!connection || connection->port.kind != SymbolKind::Port)
                    continue;

                auto& port = connection->port.as<PortSymbol>();
                if (port.direction != ArgumentDirection::In)
                    continue;

                auto* expr = connection->getExpression();
                if (!expr)
                    continue;

                auto* value = getBaseValueSymbol(*expr);
                if (!value || isExternallyDrivenPort(*value))
                    continue;

                if (!drivenSymbols.count(value)) {
                    diags.add(diag::DriverLoadConnectivity, expr->sourceRange.start());
                    return;
                }
            }
        }

        visitDefault(symbol);
    }

    void handle(const InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace driver_load_connectivity

using namespace driver_load_connectivity;

class DriverLoadConnectivity : public TidyCheck {
public:
    [[maybe_unused]] explicit DriverLoadConnectivity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        DrivenSymbolCollector collector(diagnostics);
        root.visit(collector);

        MainVisitor visitor(diagnostics, collector.drivenSymbols);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DriverLoadConnectivity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Net connected to input port of instance is undriven";
    }
    std::string name() const override { return "DriverLoadConnectivity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Net connected to input port of instance is undriven";
    }
};

REGISTER(DriverLoadConnectivity, DriverLoadConnectivity, TidyKind::Synthesis)
