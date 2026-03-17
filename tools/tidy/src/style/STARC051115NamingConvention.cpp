// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace starc051115_naming_convention {

static std::string lowerName(std::string_view name) {
    std::string lowered(name);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return lowered;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.body.getDefinition().definitionKind == DefinitionKind::Module) {
            std::unordered_map<std::string, std::string_view> namesByLowercase;

            for (auto& member : symbol.body.members()) {
                if (member.kind != SymbolKind::Variable && member.kind != SymbolKind::Port)
                    continue;

                auto lowered = lowerName(member.name);
                auto [it, inserted] = namesByLowercase.emplace(lowered, member.name);
                if (!inserted && it->second != member.name) {
                    diags.add(diag::STARC051115NamingConvention, member.location);
                    return;
                }
            }
        }

        visitDefault(symbol);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc051115_naming_convention

using namespace starc051115_naming_convention;

class STARC051115NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC051115NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC051115NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Do not use case variants of names in the same scope. (Verilog) Do not use names that differ in ca..."; }
    std::string name() const override { return "STARC051115NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Do not use case variants of names in the same scope. (Verilog) Do not use names that differ in ca..."; }
};

REGISTER(STARC051115NamingConvention, STARC051115NamingConvention, TidyKind::Style)
