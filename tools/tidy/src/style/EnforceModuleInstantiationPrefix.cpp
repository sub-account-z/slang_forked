// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"
#include "fmt/color.h"

#include "slang/ast/symbols/InstanceSymbols.h"

#include <optional>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace enforce_module_instantiation_prefix {
static bool hasExpectedPrefix(std::string_view instanceName, std::string_view prefix) {
    auto expectedPrefix = prefix.empty() ? std::string_view("i_") : prefix;
    return instanceName.starts_with(expectedPrefix);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics, std::string_view prefix) :
        TidyVisitor(diagnostics), prefix(prefix) {}

    void handle(const InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!symbol.isModule())
            return;

        for (auto& member : symbol.body.members()) {
            if (member.kind != SymbolKind::Instance)
                continue;

            auto& instance = member.as<InstanceSymbol>();
            if (instance.name == instance.getDefinition().name ||
                !hasExpectedPrefix(instance.name, prefix)) {
                diags.add(diag::EnforceModuleInstantiationPrefix, instance.location)
                    << std::string(prefix.empty() ? "i_" : prefix) << std::string(prefix);
                return;
            }
        }
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    std::string_view prefix;
};
} // namespace enforce_module_instantiation_prefix

using namespace enforce_module_instantiation_prefix;
class EnforceModuleInstantiationPrefix : public TidyCheck {
public:
    [[maybe_unused]] explicit EnforceModuleInstantiationPrefix(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        std::string_view prefix = Registry::getConfig().getCheckConfigs().moduleInstantiationPrefix;
        MainVisitor visitor(diagnostics, prefix);
        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::EnforceModuleInstantiationPrefix; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "module instantiation '{}' is not correctly prefixed with prefix: '{}'";
    }
    std::string name() const override { return "EnforceModuleInstantiationPrefix"; }
    std::string description() const override {
        return "Enforces that module instantiations in the design follows the code guidelines "
               "provided in the configuration file by the config " +
               fmt::format(fmt::emphasis::italic, "moduleInstantiationPrefix");
    }
    std::string shortDescription() const override {
        return "Enforces that module instantiations in the design follows the code guidelines "
               "provided in the configuration file";
    }
};

REGISTER(EnforceModuleInstantiationPrefix, EnforceModuleInstantiationPrefix, TidyKind::Style)
