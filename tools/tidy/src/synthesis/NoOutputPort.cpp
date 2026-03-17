// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace no_output_port {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        bool hasOutput = false;
        bool hasAnyPort = false;
        for (auto* port : symbol.getPortList()) {
            hasAnyPort = true;
            if (port->kind == SymbolKind::Port) {
                auto& p = port->as<PortSymbol>();
                if (p.direction == ArgumentDirection::Out ||
                    p.direction == ArgumentDirection::InOut) {
                    hasOutput = true;
                    break;
                }
            }
        }
        if (hasAnyPort && !hasOutput) {
            diags.add(diag::NoOutputPort, symbol.location);
        }
    }
};

} // namespace no_output_port

using namespace no_output_port;

class NoOutputPort : public TidyCheck {
public:
    [[maybe_unused]] explicit NoOutputPort(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoOutputPort; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Module with no output";
    }
    std::string name() const override { return "NoOutputPort"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Module with no output";
    }
};

REGISTER(NoOutputPort, NoOutputPort, TidyKind::Synthesis)
