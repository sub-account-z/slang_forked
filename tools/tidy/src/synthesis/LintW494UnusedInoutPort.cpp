// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/PortSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w494_unused_inout_port {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto* member : symbol.getPortList()) {
            if (!member || member->kind != SymbolKind::Port)
                continue;

            auto& port = member->as<PortSymbol>();
            if (port.direction != ArgumentDirection::InOut)
                continue;

            auto* internalSymbol = port.internalSymbol;

            bool used = false;
            symbol.visit(makeVisitor([&](auto&, const NamedValueExpression& expr) {
                auto* referenced = expr.getSymbolReference();
                if (!used && referenced &&
                    (referenced == &port || (internalSymbol && referenced == internalSymbol)))
                    used = true;
            }));

            if (!used) {
                diags.add(diag::LintW494UnusedInoutPort, port.location);
                return;
            }
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w494_unused_inout_port

using namespace lint_w494_unused_inout_port;

class LintW494UnusedInoutPort : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW494UnusedInoutPort(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW494UnusedInoutPort; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Inout port is not used";
    }
    std::string name() const override { return "LintW494UnusedInoutPort"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Inout port is not used";
    }
};

REGISTER(LintW494UnusedInoutPort, LintW494UnusedInoutPort, TidyKind::Synthesis)
