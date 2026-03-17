// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <filesystem>

using namespace slang;
using namespace slang::ast;

namespace function_file_name {

static bool hasExpectedFunctionFileName(std::string_view fileName, std::string_view functionName) {
    auto path = std::filesystem::path(fileName);
    auto stem = path.stem().string();
    auto ext = path.extension().string();
    if (ext != ".v" && ext != ".sv")
        return false;

    auto expectedSuffix = std::string("_") + std::string(functionName);
    return stem == functionName ||
           (stem.size() > expectedSuffix.size() &&
            stem.compare(stem.size() - expectedSuffix.size(), expectedSuffix.size(),
                         expectedSuffix) == 0);
}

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Function)
            return;

        if (!symbol.location)
            return;

        auto fileName = getSourceFileName(*sourceManager, symbol.location);
        if (fileName.empty())
            return;

        if (!hasExpectedFunctionFileName(fileName, symbol.name))
            diags.add(diag::FunctionFileName, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace function_file_name

using namespace function_file_name;

class FunctionFileName : public TidyCheck {
public:
    [[maybe_unused]] explicit FunctionFileName(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::FunctionFileName; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A file containing a function definition should be named '<functionname>.v' or '<functionname>.sv'";
    }
    std::string name() const override { return "FunctionFileName"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A file containing a function definition should be named after that function";
    }
};

REGISTER(FunctionFileName, FunctionFileName, TidyKind::Style)
