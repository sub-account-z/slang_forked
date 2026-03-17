// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/ConversionExpression.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <vector>

using namespace slang;
using namespace slang::ast;

namespace starc021212_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (AssignmentExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<AssignmentExpression>().left());

    if (ConversionExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ConversionExpression>().operand());

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isNandPrimitive(const PrimitiveInstanceSymbol& symbol) {
    return symbol.primitiveType.name == "nand";
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    struct GateInfo {
        SourceLocation location;
        const ValueSymbol* output = nullptr;
        std::vector<const ValueSymbol*> inputs;
    };

    std::vector<GateInfo> nandGates;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isNandPrimitive(symbol))
            return;

        auto connections = symbol.getPortConnections();
        if (connections.empty())
            return;

        GateInfo gate;
        gate.location = symbol.location;
        gate.output = getBaseValueSymbol(*connections[0]);
        for (size_t i = 1; i < connections.size(); ++i) {
            if (auto* input = getBaseValueSymbol(*connections[i]))
                gate.inputs.push_back(input);
        }

        if (!gate.output || gate.inputs.empty())
            return;

        auto contains = [](const std::vector<const ValueSymbol*>& inputs, const ValueSymbol* target) {
            return std::find(inputs.begin(), inputs.end(), target) != inputs.end();
        };

        for (const auto& other : nandGates) {
            if (other.output && contains(gate.inputs, other.output) &&
                contains(other.inputs, gate.output)) {
                diags.add(diag::STARC021212StructuralGuideline, gate.location);
                return;
            }
        }

        nandGates.push_back(std::move(gate));
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021212_structural_guideline

using namespace starc021212_structural_guideline;

class STARC021212StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021212StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021212StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not describe latch structures using cross-coupled NAND primitives";
    }
    std::string name() const override { return "STARC021212StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects cross-coupled NAND latch structures";
    }
};

REGISTER(STARC021212StructuralGuideline, STARC021212StructuralGuideline, TidyKind::Style)
