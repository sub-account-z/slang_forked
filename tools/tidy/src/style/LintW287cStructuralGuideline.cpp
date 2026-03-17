// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/PortSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w287c_structural_guideline {
struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& instance : symbol.membersOfType<InstanceSymbol>()) {
            if (!instance.isModule())
                continue;

            for (auto* connection : instance.getPortConnections()) {
                if (!connection || connection->port.kind != SymbolKind::Port)
                    continue;

                auto& port = connection->port.as<PortSymbol>();
                if (port.direction != ArgumentDirection::InOut)
                    continue;

                if (!connection->getExpression()) {
                    diags.add(diag::LintW287cStructuralGuideline, instance.location);
                    return;
                }
            }
        }

        visitDefault(symbol);
    }
};

} // namespace lint_w287c_structural_guideline

using namespace lint_w287c_structural_guideline;

class LintW287cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW287cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW287cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "inout port of an instance must be explicitly connected";
    }
    std::string name() const override { return "LintW287cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Requires inout ports on instances to be explicitly connected";
    }
};

REGISTER(LintW287cStructuralGuideline, LintW287cStructuralGuideline, TidyKind::Style)
