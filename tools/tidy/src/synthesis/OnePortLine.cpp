// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace one_port_line {

struct PortSyntaxVisitor : SyntaxVisitor<PortSyntaxVisitor> {
    std::optional<SourceLocation> violation;

    void handle(const PortDeclarationSyntax& syntax) {
        if (!violation && syntax.declarators.size() > 1)
            violation = syntax.sourceRange().start();

        if (!violation)
            visitDefault(syntax);
    }
};

} // namespace one_port_line

using namespace one_port_line;

class OnePortLine : public TidyCheck {
public:
    [[maybe_unused]] explicit OnePortLine(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        PortSyntaxVisitor visitor;
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (!syntaxTree)
                continue;

            syntaxTree->root().visit(visitor);
            if (visitor.violation) {
                diagnostics.add(diag::OnePortLine, *visitor.violation);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::OnePortLine; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "No more than one port should be declared per line";
    }
    std::string name() const override { return "OnePortLine"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "No more than one port should be declared per line";
    }
};

REGISTER(OnePortLine, OnePortLine, TidyKind::Synthesis)
