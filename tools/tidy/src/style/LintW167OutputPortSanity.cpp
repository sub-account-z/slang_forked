// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/PortSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w167_output_port_sanity {
struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        bool hasAnyPort = false;
        for (auto* port : symbol.getPortList()) {
            if (!port || port->kind != SymbolKind::Port)
                continue;

            hasAnyPort = true;
            break;
        }

        if (!hasAnyPort)
            diags.add(diag::LintW167OutputPortSanity, symbol.location);

        visitDefault(symbol);
    }
};

} // namespace lint_w167_output_port_sanity

using namespace lint_w167_output_port_sanity;

class LintW167OutputPortSanity : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW167OutputPortSanity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW167OutputPortSanity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Module has no input or output ports";
    }
    std::string name() const override { return "LintW167OutputPortSanity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Module has no input or output ports";
    }
};

REGISTER(LintW167OutputPortSanity, LintW167OutputPortSanity, TidyKind::Style)
