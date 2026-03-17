// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace bit_order {

static void reportBitOrderViolation(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::BitOrder, location);
}

static bool hasBadBitOrder(const Type& type) {
    const auto& canonical = type.getCanonicalType();

    if (canonical.kind == SymbolKind::PackedArrayType) {
        auto& packed = canonical.as<PackedArrayType>();
        if (!packed.range.isLittleEndian())
            return true;
        return hasBadBitOrder(packed.elementType);
    }

    if (canonical.kind == SymbolKind::FixedSizeUnpackedArrayType) {
        auto& unpacked = canonical.as<FixedSizeUnpackedArrayType>();
        if (unpacked.range.isLittleEndian())
            return true;
        return hasBadBitOrder(unpacked.elementType);
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (hasBadBitOrder(symbol.getType()))
            reportBitOrderViolation(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace bit_order

using namespace bit_order;

class BitOrder : public TidyCheck {
public:
    [[maybe_unused]] explicit BitOrder(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::BitOrder; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Bit order specification should follow the recommended convention";
    }
    std::string name() const override { return "BitOrder"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Bit order specification should follow the recommended convention";
    }
};

REGISTER(BitOrder, BitOrder, TidyKind::Synthesis)
