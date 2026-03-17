// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/MiscStatements.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace no_disable_in_function {

struct DisableSyntaxVisitor : slang::syntax::SyntaxVisitor<DisableSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const slang::syntax::DisableStatementSyntax& syntax) {
        if (!location)
            location = syntax.disable.location();
    }

    void visitDefault(const slang::syntax::SyntaxNode& node) {
        if (!location)
            slang::syntax::SyntaxVisitor<DisableSyntaxVisitor>::visitDefault(node);
    }
};

struct DisableVisitor : ASTVisitor<DisableVisitor, true, true, false, true> {
    Diagnostics& diags;

    explicit DisableVisitor(Diagnostics& diags) : diags(diags) {}

    void handle(const DisableStatement& stmt) {
        diags.add(diag::NoDisableInFunction, stmt.sourceRange.start());
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        DisableVisitor visitor(diags);
        symbol.visitStmts(visitor);

        if (diags.empty() && symbol.getSyntax()) {
            DisableSyntaxVisitor syntaxVisitor;
            symbol.getSyntax()->visit(syntaxVisitor);
            if (syntaxVisitor.location)
                diags.add(diag::NoDisableInFunction, *syntaxVisitor.location);
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_disable_in_function

using namespace no_disable_in_function;

class NoDisableInFunction : public TidyCheck {
public:
    [[maybe_unused]] explicit NoDisableInFunction(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoDisableInFunction; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Disable statements in functions may not be synthesizable";
    }
    std::string name() const override { return "NoDisableInFunction"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Disable statements in functions may not be synthesizable";
    }
};

REGISTER(NoDisableInFunction, NoDisableInFunction, TidyKind::Synthesis)
