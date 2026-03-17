// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021121a_naming_convention {

static constexpr size_t kMinModuleNameLength = 3;
static constexpr size_t kMaxModuleNameLength = 32;

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CompilationUnitSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        for (auto& member : symbol.members()) {
            if (member.kind != SymbolKind::Definition)
                continue;

            auto& definition = member.as<DefinitionSymbol>();
            if (definition.definitionKind == DefinitionKind::Module &&
                (definition.name.size() < kMinModuleNameLength ||
                 definition.name.size() > kMaxModuleNameLength)) {
                diags.add(diag::STARC021121aNamingConvention, definition.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021121a_naming_convention

using namespace starc021121a_naming_convention;

class STARC021121aNamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021121aNamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto* topInstance : root.topInstances) {
            auto& definition = topInstance->getDefinition();
            if (definition.definitionKind != DefinitionKind::Module)
                continue;

            if (definition.name.size() < kMinModuleNameLength ||
                definition.name.size() > kMaxModuleNameLength) {
                diagnostics.add(diag::STARC021121aNamingConvention, definition.location);
                return false;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021121aNamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Module names should be between number of characters in length specified by parameters STARC2002_M..."; }
    std::string name() const override { return "STARC021121aNamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Module names should be between number of characters in length specified by parameters STARC2002_M..."; }
};

REGISTER(STARC021121aNamingConvention, STARC021121aNamingConvention, TidyKind::Style)
