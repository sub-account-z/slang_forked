// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/symbols/InstanceSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace primitive_gate_bus_connection {

static bool isTargetPrimitive(std::string_view name) {
    return name == "and" || name == "or" || name == "xor" || name == "nand" ||
           name == "nor" || name == "xnor" || name == "not" || name == "buf" ||
           name == "bufif0" || name == "bufif1" || name == "notif0" || name == "notif1";
}

static bool isBusConnection(const Expression& expr) {
    // Gate connections may have an implicit conversion to 1-bit logic.
    // Look through it to check the actual signal width.
    const Expression* e = &expr;
    if (e->kind == ExpressionKind::Conversion) {
        auto& conv = e->as<ConversionExpression>();
        if (conv.isImplicit())
            e = &conv.operand();
    }
    return e->type->getSelectableWidth() > 1;
}

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isTargetPrimitive(symbol.primitiveType.name))
            return;

        for (const auto* connection : symbol.getPortConnections()) {
            if (!connection || !isBusConnection(*connection))
                continue;

            auto location =
                getExpressionSourceLocation(*connection).value_or(symbol.location);
            diags.add(diag::PrimitiveGateBusConnection, location) << symbol.primitiveType.name;
        }
    }
};

} // namespace primitive_gate_bus_connection

using namespace primitive_gate_bus_connection;

class PrimitiveGateBusConnection final : public TidyCheck {
public:
    explicit PrimitiveGateBusConnection(TidyKind kind,
                                        std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::PrimitiveGateBusConnection; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "primitive gate '{}' must not use bus connections";
    }

    std::string name() const override { return "PrimitiveGateBusConnection"; }

    std::string description() const override {
        return R"(Reject bus-width connections on primitive gates.

Examples:
1. violation: and g1(y, bus_a, b);
2. violation: or g1(y, a, bus_b);
3. violation: xor g1(bus_y, a, b);
4. pass: and g1(y, a, b);
5. pass: xor g1(y, a[0], b);)";
    }

    std::string shortDescription() const override {
        return "Rejects bus-width connections on primitive gates";
    }
};

REGISTER(PrimitiveGateBusConnection, PrimitiveGateBusConnection, TidyKind::Synthesis)