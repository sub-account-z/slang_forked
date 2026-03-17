// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace no_verilog_prims {

static bool isProhibitedPrimitive(const PrimitiveInstanceSymbol&) {
    return true;
}

static void reportPrimitiveUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::NoVerilogPrims, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isProhibitedPrimitive(symbol))
            reportPrimitiveUsage(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_verilog_prims

using namespace no_verilog_prims;

class NoVerilogPrims : public TidyCheck {
public:
    [[maybe_unused]] explicit NoVerilogPrims(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoVerilogPrims; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Verilog primitives are prohibited";
    }
    std::string name() const override { return "NoVerilogPrims"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Verilog primitives are prohibited";
    }
};

REGISTER(NoVerilogPrims, NoVerilogPrims, TidyKind::Synthesis)
