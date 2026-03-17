// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/ast/types/AllTypes.h"

#include <vector>

using namespace slang;
using namespace slang::ast;

namespace check_swapped_index {

static void collectPackedRanges(const Type& type, std::vector<ConstantRange>& ranges) {
    const auto& canonical = type.getCanonicalType();
    if (canonical.kind != SymbolKind::PackedArrayType)
        return;

    auto& packed = canonical.as<PackedArrayType>();
    ranges.push_back(packed.range);
    collectPackedRanges(packed.elementType, ranges);
}

static bool hasSwappedPackedIndices(const Type& portType, const Type& connType) {
    std::vector<ConstantRange> portRanges;
    std::vector<ConstantRange> connRanges;
    collectPackedRanges(portType, portRanges);
    collectPackedRanges(connType, connRanges);

    if (portRanges.size() < 2 || portRanges.size() != connRanges.size())
        return false;

    bool identical = true;
    bool reversed = true;
    auto count = portRanges.size();
    for (size_t i = 0; i < count; ++i) {
        identical &= portRanges[i].width() == connRanges[i].width();
        reversed &= portRanges[i].width() == connRanges[count - 1 - i].width();
    }

    return reversed && !identical;
}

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& instance : symbol.membersOfType<InstanceSymbol>()) {
            if (!instance.isModule())
                continue;

            for (auto* connection : instance.getPortConnections()) {
                if (!PortSymbol::isKind(connection->port.kind))
                    continue;

                auto* expr = connection->getExpression();
                if (!expr)
                    continue;

                auto& port = connection->port.as<PortSymbol>();
                const Type* connectedType = expr->type;
                if (auto* value = getBaseValueSymbol(*expr))
                    connectedType = &value->getType();

                if (hasSwappedPackedIndices(port.getType(), *connectedType)) {
                    diags.add(diag::CheckSwappedIndex, expr->sourceRange.start());
                    return;
                }
            }
        }

        visitDefault(symbol);
    }
};

} // namespace check_swapped_index

using namespace check_swapped_index;

class CheckSwappedIndex : public TidyCheck {
public:
    [[maybe_unused]] explicit CheckSwappedIndex(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::CheckSwappedIndex; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use bus signals with swapped indexes while instantiation";
    }
    std::string name() const override { return "CheckSwappedIndex"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use bus signals with swapped indexes while instantiation";
    }
};

REGISTER(CheckSwappedIndex, CheckSwappedIndex, TidyKind::Style)
