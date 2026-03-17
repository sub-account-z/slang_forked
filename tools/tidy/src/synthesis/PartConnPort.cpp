// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace part_conn_port {

struct ConnectionSyntaxVisitor : SyntaxVisitor<ConnectionSyntaxVisitor> {
    std::optional<SourceLocation> violation;

    void handle(const HierarchicalInstanceSyntax& syntax) {
        if (!violation && syntax.openParen && syntax.closeParen && syntax.connections.empty())
            violation = syntax.openParen.location();

        if (!violation)
            visitDefault(syntax);
    }
};

} // namespace part_conn_port

using namespace part_conn_port;

class PartConnPort : public TidyCheck {
public:
    [[maybe_unused]] explicit PartConnPort(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        ConnectionSyntaxVisitor visitor;
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (!syntaxTree)
                continue;

            syntaxTree->root().visit(visitor);
            if (visitor.violation) {
                diagnostics.add(diag::PartConnPort, *visitor.violation);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::PartConnPort; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Port is unconnected or partially connected";
    }
    std::string name() const override { return "PartConnPort"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Port is unconnected or partially connected";
    }
};

REGISTER(PartConnPort, PartConnPort, TidyKind::Synthesis)
