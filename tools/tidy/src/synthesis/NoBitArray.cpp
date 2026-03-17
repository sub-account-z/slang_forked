// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace no_bit_array {

static void reportOneBitBus(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::NoBitArray, location);
}

static bool isOneBitBus(const Type& type) {
    if (!type.hasFixedRange() || type.isScalar())
        return false;

    auto range = type.getFixedRange();
    return range.width() == 1;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.kind != SymbolKind::Variable ||
            (symbol.flags & VariableFlags::CompilerGenerated) != VariableFlags::None)
            return;

        if (isOneBitBus(symbol.getType()))
            reportOneBitBus(diags, symbol.location);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isOneBitBus(symbol.getType()))
            reportOneBitBus(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_bit_array

using namespace no_bit_array;

class NoBitArray : public TidyCheck {
public:
    [[maybe_unused]] explicit NoBitArray(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoBitArray; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use one-pin buses";
    }
    std::string name() const override { return "NoBitArray"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use one-pin buses";
    }
};

REGISTER(NoBitArray, NoBitArray, TidyKind::Synthesis)
