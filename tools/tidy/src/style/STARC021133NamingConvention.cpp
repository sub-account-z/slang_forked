// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/ParameterSymbols.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace starc021133_naming_convention {

static bool isBasicSnakeCase(std::string_view name) {
    static const std::regex pattern(R"(^[a-z][a-z0-9]*(?:_[a-z0-9]+)*$)");
    return std::regex_match(name.begin(), name.end(), pattern);
}

static void reportNamingViolation(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC021133NamingConvention, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!isBasicSnakeCase(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::PortSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!isBasicSnakeCase(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::ParameterSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!isBasicSnakeCase(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!isBasicSnakeCase(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021133_naming_convention

using namespace starc021133_naming_convention;

class STARC021133NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021133NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021133NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Basic naming Signal names, port names, parameter names, define names and function names should be..."; }
    std::string name() const override { return "STARC021133NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Basic naming Signal names, port names, parameter names, define names and function names should be..."; }
};

REGISTER(STARC021133NamingConvention, STARC021133NamingConvention, TidyKind::Style)
