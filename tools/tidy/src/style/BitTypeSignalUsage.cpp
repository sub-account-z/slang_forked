// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace bit_type_signal_usage {

static void reportBitTypeUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::BitTypeSignalUsage, location);
}

static bool isBitType(const Type& type) {
    auto& canonical = type.getCanonicalType();
    if (canonical.kind == SymbolKind::ScalarType)
        return canonical.as<ScalarType>().scalarKind == ScalarType::Bit;

    if (canonical.kind == SymbolKind::PackedArrayType)
        return isBitType(canonical.as<PackedArrayType>().elementType);

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.kind != SymbolKind::Variable ||
            (symbol.flags & VariableFlags::CompilerGenerated) != VariableFlags::None)
            return;

        if (isBitType(symbol.getType()))
            reportBitTypeUsage(diags, symbol.location);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isBitType(symbol.getType()))
            reportBitTypeUsage(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace bit_type_signal_usage

using namespace bit_type_signal_usage;

class BitTypeSignalUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit BitTypeSignalUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::BitTypeSignalUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Bit data type signal has been used in the design";
    }
    std::string name() const override { return "BitTypeSignalUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Bit data type signal has been used in the design";
    }
};

REGISTER(BitTypeSignalUsage, BitTypeSignalUsage, TidyKind::Style)
