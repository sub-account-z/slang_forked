// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <string_view>
#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc021143_naming_convention {

} // namespace starc021143_naming_convention

using namespace starc021143_naming_convention;

class STARC021143NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021143NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        std::unordered_map<std::string_view, const DefinitionSymbol*> parameterOwners;
        std::unordered_set<const DefinitionSymbol*> visitedDefinitions;

        for (auto* topInstance : root.topInstances) {
            auto& definition = topInstance->getDefinition();
            if (definition.definitionKind != DefinitionKind::Module)
                continue;

            if (!visitedDefinitions.emplace(&definition).second)
                continue;

            for (auto& parameter : definition.parameters) {
                auto [it, inserted] = parameterOwners.emplace(parameter.name, &definition);
                if (!inserted && it->second != &definition) {
                    diagnostics.add(diag::STARC021143NamingConvention, parameter.location);
                    return false;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021143NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Do not use parameters with same name for different modules. (Verilog) Do not use constant declara..."; }
    std::string name() const override { return "STARC021143NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Do not use parameters with same name for different modules. (Verilog) Do not use constant declara..."; }
};

REGISTER(STARC021143NamingConvention, STARC021143NamingConvention, TidyKind::Style)
