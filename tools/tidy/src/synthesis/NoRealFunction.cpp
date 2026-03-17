// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/SubroutineSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace no_real_function {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        if (symbol.getReturnType().isFloating())
            diags.add(diag::NoRealFunction, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace no_real_function

using namespace no_real_function;

class NoRealFunction : public TidyCheck {
public:
    [[maybe_unused]] explicit NoRealFunction(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoRealFunction; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Functions of type real are not synthesizable";
    }
    std::string name() const override { return "NoRealFunction"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Functions of type real are not synthesizable";
    }
};

REGISTER(NoRealFunction, NoRealFunction, TidyKind::Synthesis)
