// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace named_port_association {

struct PortConnectionVisitor : SyntaxVisitor<PortConnectionVisitor> {
    void handle(const OrderedPortConnectionSyntax& conn) { foundPorts.push_back(&conn); }

    std::vector<const OrderedPortConnectionSyntax*> foundPorts;
};

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!symbol.getSyntax())
            return;

        PortConnectionVisitor visitor;
        symbol.getSyntax()->visit(visitor);
        for (const auto* conn : visitor.foundPorts)
            diags.add(diag::NamedPortAssociation, conn->getFirstToken().location());
    }
};

} // namespace named_port_association

using namespace named_port_association;

class NamedPortAssociation final : public TidyCheck {
public:
    explicit NamedPortAssociation(TidyKind kind,
                                  std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NamedPortAssociation; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "use named port association instead of positional port connections";
    }

    std::string name() const override { return "NamedPortAssociation"; }

    std::string description() const override {
        return R"(Require named association for module / interface instantiations.

Examples:
1. violation: child u0(a, b, y);
2. violation: child u1(clk_i, rst_ni, q_o);
3. violation: fifo u2(wdata, wen, rdata, ren, full, empty);
4. pass: child u0(.a(a), .b(b), .y(y));
5. pass: fifo u2(.wdata_i(wdata), .wen_i(wen), .rdata_o(rdata), .ren_i(ren), .full_o(full), .empty_o(empty));)";
    }

    std::string shortDescription() const override {
        return "Requires named association for module and interface instantiations";
    }
};

REGISTER(NamedPortAssociation, NamedPortAssociation, TidyKind::Style)