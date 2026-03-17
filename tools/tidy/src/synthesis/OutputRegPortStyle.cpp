// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/PortSymbols.h"
#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace output_reg_port_style {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto* member : symbol.getPortList()) {
            if (!member || member->kind != SymbolKind::Port)
                continue;

            auto& port = member->as<PortSymbol>();
            auto& type = port.getType().getCanonicalType();
            if (port.direction == ArgumentDirection::Out &&
                IntegralType::isKind(type.kind) && type.as<IntegralType>().isDeclaredReg())
                diags.add(diag::OutputRegPortStyle, port.location);
        }

        visitDefault(symbol);
    }
};

} // namespace output_reg_port_style

using namespace output_reg_port_style;

class OutputRegPortStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit OutputRegPortStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::OutputRegPortStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Avoid declaring output ports with the legacy reg storage type";
    }
    std::string name() const override { return "OutputRegPortStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Avoid declaring output ports with the legacy reg storage type";
    }
};

REGISTER(OutputRegPortStyle, OutputRegPortStyle, TidyKind::Synthesis)
