// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace reserve_name {

static std::string lowerName(std::string_view name) {
    std::string lowered(name);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return lowered;
}

static bool isReservedPowerName(std::string_view name) {
    static constexpr std::array<std::string_view, 5> reservedNames = {
        "vdd", "vss", "vcc", "gnd", "vref"
    };

    auto lowered = lowerName(name);
    return std::find(reservedNames.begin(), reservedNames.end(), lowered) != reservedNames.end();
}

static void reportReservedPowerName(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ReserveName, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const DefinitionSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if ((symbol.definitionKind == DefinitionKind::Module ||
             symbol.definitionKind == DefinitionKind::Interface ||
             symbol.definitionKind == DefinitionKind::Program) &&
            isReservedPowerName(symbol.name)) {
            reportReservedPowerName(diags, symbol.location);
        }
    }

    void handle(const slang::ast::InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedPowerName(symbol.name))
            reportReservedPowerName(diags, symbol.location);

        visitDefault(symbol);
    }

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedPowerName(symbol.name))
            reportReservedPowerName(diags, symbol.location);
    }

    void handle(const slang::ast::PortSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedPowerName(symbol.name))
            reportReservedPowerName(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace reserve_name

using namespace reserve_name;

class ReserveName : public TidyCheck {
public:
    [[maybe_unused]] explicit ReserveName(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ReserveName; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "VDD/VSS/VCC/GND/VREF are used as the name of modules/instances/nets/ports"; }
    std::string name() const override { return "ReserveName"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "VDD/VSS/VCC/GND/VREF are used as the name of modules/instances/nets/ports"; }
};

REGISTER(ReserveName, ReserveName, TidyKind::Style)
