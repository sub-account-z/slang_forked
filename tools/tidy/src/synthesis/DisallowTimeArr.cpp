// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace disallow_time_arr {

static void reportTimeArray(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::DisallowTimeArr, location);
}

static bool isTimeArray(const Type& type) {
    auto& canonical = type.getCanonicalType();
    if (canonical.kind != SymbolKind::FixedSizeUnpackedArrayType)
        return false;

    auto& elem = canonical.as<FixedSizeUnpackedArrayType>().elementType.getCanonicalType();
    return elem.kind == SymbolKind::PredefinedIntegerType &&
           elem.as<PredefinedIntegerType>().integerKind == PredefinedIntegerType::Time;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.kind == SymbolKind::Variable && isTimeArray(symbol.getType()))
            reportTimeArray(diags, symbol.location);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isTimeArray(symbol.getType()))
            reportTimeArray(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace disallow_time_arr

using namespace disallow_time_arr;

class DisallowTimeArr : public TidyCheck {
public:
    [[maybe_unused]] explicit DisallowTimeArr(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DisallowTimeArr; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Array of time is not allowed";
    }
    std::string name() const override { return "DisallowTimeArr"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Array of time is not allowed";
    }
};

REGISTER(DisallowTimeArr, DisallowTimeArr, TidyKind::Synthesis)
