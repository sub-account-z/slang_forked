// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace low_to_high_packed_range {

static void reportLowToHighRange(Diagnostics& diags, SourceLocation location, std::string_view name) {
    diags.add(diag::LowToHighPackedRange, location) << name;
}

static bool isCompilerGenerated(const VariableSymbol& symbol) {
    return (symbol.flags & VariableFlags::CompilerGenerated) != VariableFlags::None;
}

static bool hasLowToHighPackedRange(const Type& type) {
    const Type& canonical = type.getCanonicalType();
    if (canonical.kind != SymbolKind::PackedArrayType)
        return false;

    return !canonical.as<PackedArrayType>().range.isLittleEndian();
}

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.kind != SymbolKind::Variable || isCompilerGenerated(symbol))
            return;

        if (hasLowToHighPackedRange(symbol.getType()))
            reportLowToHighRange(diags, symbol.location, symbol.name);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (hasLowToHighPackedRange(symbol.getType()))
            reportLowToHighRange(diags, symbol.location, symbol.name);
    }
};

} // namespace low_to_high_packed_range

using namespace low_to_high_packed_range;

class LowToHighPackedRange final : public TidyCheck {
public:
    explicit LowToHighPackedRange(TidyKind kind,
                                  std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LowToHighPackedRange; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "packed range for '{}' should be declared high-to-low";
    }

    std::string name() const override { return "LowToHighPackedRange"; }

    std::string description() const override {
        return R"(Require packed ranges to use descending index order.

Examples:
1. violation: logic [0:7] data;
2. violation: wire [0:31] addr;
3. violation: bit [0:3] state;
4. pass: logic [7:0] data;
5. pass: wire [31:0] addr;)";
    }

    std::string shortDescription() const override {
        return "Requires packed ranges to use descending index order";
    }
};

REGISTER(LowToHighPackedRange, LowToHighPackedRange, TidyKind::Style)