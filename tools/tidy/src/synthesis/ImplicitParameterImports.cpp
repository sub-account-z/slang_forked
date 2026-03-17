// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/ast/symbols/ParameterSymbols.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace implicit_parameter_imports {

static std::unordered_map<std::string_view, std::unordered_set<std::string_view>> collectPackageParams(
    const RootSymbol& root) {
    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> paramsByPackage;
    for (auto* package : root.getCompilation().getPackages()) {
        if (!package)
            continue;

        auto& params = paramsByPackage[package->name];
        for (auto& member : package->membersOfType<ParameterSymbol>()) {
            if (member.isLocalParam())
                params.emplace(member.name);
        }
    }

    return paramsByPackage;
}

static bool scopeImportsParam(
    const Scope& scope, std::string_view paramName,
    const std::unordered_map<std::string_view, std::unordered_set<std::string_view>>& paramsByPackage) {
    auto* importData = scope.getWildcardImportData();
    if (!importData)
        return false;

    for (auto* wildcardImport : importData->wildcardImports) {
        if (!wildcardImport)
            continue;

        auto* package = wildcardImport->getPackage();
        if (!package)
            continue;

        auto found = paramsByPackage.find(package->name);
        if (found == paramsByPackage.end())
            continue;

        if (found->second.count(paramName))
            return true;
    }

    return false;
}

static bool hasImplicitImportedParamRedefinition(
    const ParameterSymbol& parameter,
    const std::unordered_map<std::string_view, std::unordered_set<std::string_view>>& paramsByPackage) {
    if (!parameter.isLocalParam())
        return false;

    auto* scope = parameter.getParentScope();
    while (scope) {
        if (scopeImportsParam(*scope, parameter.name, paramsByPackage))
            return true;

        auto& scopeSymbol = scope->asSymbol();
        scope = scopeSymbol.getParentScope();
    }

    return false;
}

static void reportImplicitRedefinition(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ImplicitParameterImports, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> paramsByPackage;
    std::unordered_set<const ParameterSymbol*> reported;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void reportIfNeeded(const ParameterSymbol& symbol) {
        if (reported.emplace(&symbol).second)
            reportImplicitRedefinition(diags, symbol.location);
    }

    template<typename TSymbol>
    void reportLocalParamConflictsInMembers(const TSymbol& symbol,
                                            const std::unordered_set<std::string_view>& importedParams) {
        for (auto& member : symbol.members()) {
            auto* parameter = member.template as_if<ParameterSymbol>();
            if (!parameter || !parameter->isLocalParam())
                continue;

            if (importedParams.count(parameter->name))
                reportIfNeeded(*parameter);
        }
    }

    void reportAncestorScopeConflicts(const Scope& scope) {
        std::unordered_set<std::string_view> importedParams;
        auto* importData = scope.getWildcardImportData();
        if (!importData)
            return;

        for (auto* wildcardImport : importData->wildcardImports) {
            if (!wildcardImport)
                continue;

            auto* package = wildcardImport->getPackage();
            if (!package)
                continue;

            auto found = paramsByPackage.find(package->name);
            if (found == paramsByPackage.end())
                continue;

            importedParams.insert(found->second.begin(), found->second.end());
        }

        if (importedParams.empty())
            return;

        auto* parentScope = scope.asSymbol().getParentScope();
        while (parentScope) {
            auto& parentSymbol = parentScope->asSymbol();
            switch (parentSymbol.kind) {
                case SymbolKind::CompilationUnit:
                    reportLocalParamConflictsInMembers(parentSymbol.as<CompilationUnitSymbol>(),
                                                       importedParams);
                    break;
                case SymbolKind::InstanceBody:
                    reportLocalParamConflictsInMembers(parentSymbol.as<InstanceBodySymbol>(),
                                                       importedParams);
                    break;
                case SymbolKind::Subroutine:
                    reportLocalParamConflictsInMembers(parentSymbol.as<SubroutineSymbol>(),
                                                       importedParams);
                    break;
                default:
                    break;
            }

            parentScope = parentSymbol.getParentScope();
        }
    }

    void handle(const slang::ast::RootSymbol& symbol) {
        paramsByPackage = collectPackageParams(symbol);
        visitDefault(symbol);
    }

    void handle(const ParameterSymbol& symbol) {
        if (hasImplicitImportedParamRedefinition(symbol, paramsByPackage))
            reportIfNeeded(symbol);
    }

    void handle(const slang::ast::CompilationUnitSymbol& symbol) {
        reportAncestorScopeConflicts(symbol);
        visitDefault(symbol);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        reportAncestorScopeConflicts(symbol);
        visitDefault(symbol);
    }

    void handle(const slang::ast::SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        reportAncestorScopeConflicts(symbol);
        visitDefault(symbol);
    }
};

} // namespace implicit_parameter_imports

using namespace implicit_parameter_imports;

class ImplicitParameterImports : public TidyCheck {
public:
    [[maybe_unused]] explicit ImplicitParameterImports(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ImplicitParameterImports; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Report re-definition of a localparam implicitly imported from a package";
    }
    std::string name() const override { return "ImplicitParameterImports"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Report re-definition of a localparam implicitly imported from a package";
    }
};

REGISTER(ImplicitParameterImports, ImplicitParameterImports, TidyKind::Synthesis)
