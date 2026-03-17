// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace lint_w210_structural_guideline {

struct PortConnectionVisitor : SyntaxVisitor<PortConnectionVisitor> {
    void handle(const OrderedPortConnectionSyntax& conn) { foundPorts.push_back(&conn); }

    std::vector<const OrderedPortConnectionSyntax*> foundPorts;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* syntax = symbol.getSyntax();
        if (!syntax)
            return;

        PortConnectionVisitor visitor;
        syntax->visit(visitor);
        if (visitor.foundPorts.empty())
            return;

        auto expectedCount = symbol.getPortList().size();
        if (visitor.foundPorts.size() != expectedCount)
            diags.add(diag::LintW210StructuralGuideline,
                      visitor.foundPorts.front()->sourceRange().start());
    }
};

} // namespace lint_w210_structural_guideline

using namespace lint_w210_structural_guideline;

class LintW210StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW210StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW210StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Number of connections made to an instance does not match number of ports on master";
    }
    std::string name() const override { return "LintW210StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Number of connections made to an instance does not match number of ports on master";
    }
};

REGISTER(LintW210StructuralGuideline, LintW210StructuralGuideline, TidyKind::Style)
