// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <filesystem>
#include <string>
#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc021111_naming_convention {

static std::string getSourceFileName(const SourceManager& sourceManager, SourceLocation location) {
    auto fileName = sourceManager.getFileName(location);
    if (!fileName.empty())
        return std::string(fileName);

    auto buffer = location.buffer();
    auto fullPath = sourceManager.getFullPath(buffer);
    if (!fullPath.empty())
        return fullPath.string();

    return std::string(sourceManager.getRawFileName(buffer));
}

static bool hasExpectedModuleFileName(std::string_view fileName, std::string_view moduleName) {
    auto path = std::filesystem::path(fileName);
    auto stem = path.stem().string();
    auto ext = path.extension().string();
    if (ext != ".v" && ext != ".sv")
        return false;

    auto expectedSuffix = std::string("_") + std::string(moduleName);
    return stem == moduleName ||
           (stem.size() > expectedSuffix.size() &&
            stem.compare(stem.size() - expectedSuffix.size(), expectedSuffix.size(),
                         expectedSuffix) == 0);
}

} // namespace starc021111_naming_convention

using namespace starc021111_naming_convention;

class STARC021111NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021111NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        std::unordered_map<std::string, size_t> modulesPerFile;
        std::unordered_set<const DefinitionSymbol*> visitedDefinitions;

        for (auto* topInstance : root.topInstances) {
            auto& definition = topInstance->getDefinition();
            if (definition.definitionKind != DefinitionKind::Module)
                continue;

            if (!visitedDefinitions.emplace(&definition).second)
                continue;

            auto fileName = getSourceFileName(*Registry::getSourceManager(), definition.location);
            if (fileName.empty())
                continue;

            modulesPerFile[fileName]++;
        }

        visitedDefinitions.clear();

        for (auto* topInstance : root.topInstances) {
            auto& definition = topInstance->getDefinition();
            if (definition.definitionKind != DefinitionKind::Module)
                continue;

            if (!visitedDefinitions.emplace(&definition).second)
                continue;

            auto fileName = getSourceFileName(*Registry::getSourceManager(), definition.location);
            if (fileName.empty())
                continue;

            if (modulesPerFile[fileName] > 1 || !hasExpectedModuleFileName(fileName, definition.name)) {
                diagnostics.add(diag::STARC021111NamingConvention, definition.location);
                return false;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021111NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Source file name should be same as the name of the module in the file. (Verilog) File names conta...";
    }
    std::string name() const override { return "STARC021111NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Source file name should be same as the name of the module in the file. (Verilog) File names conta...";
    }
};

REGISTER(STARC021111NamingConvention, STARC021111NamingConvention, TidyKind::Style)
