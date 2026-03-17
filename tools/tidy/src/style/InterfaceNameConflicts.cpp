// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/CompilationUnitSymbols.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <string>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace interface_name_conflicts {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.body.getDefinition().definitionKind == DefinitionKind::Module) {
            std::unordered_set<std::string_view> localSignalNames;

            for (auto& member : symbol.body.members()) {
                if (member.kind == SymbolKind::Variable || member.kind == SymbolKind::Port)
                    localSignalNames.emplace(member.name);
            }

            for (auto& member : symbol.body.members()) {
                if (member.kind != SymbolKind::Instance)
                    continue;

                auto& childInstance = member.as<InstanceSymbol>();
                if (childInstance.body.getDefinition().definitionKind != DefinitionKind::Interface)
                    continue;

                for (auto& interfaceMember : childInstance.body.members()) {
                    if (interfaceMember.kind != SymbolKind::Variable &&
                        interfaceMember.kind != SymbolKind::Port)
                        continue;

                    std::string expandedName;
                    expandedName.reserve(childInstance.name.size() + interfaceMember.name.size() + 1);
                    expandedName.append(childInstance.name);
                    expandedName.push_back('_');
                    expandedName.append(interfaceMember.name);

                    if (localSignalNames.contains(expandedName)) {
                        diags.add(diag::InterfaceNameConflicts, member.location);
                        return;
                    }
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

} // namespace interface_name_conflicts

using namespace interface_name_conflicts;

class InterfaceNameConflicts : public TidyCheck {
public:
    [[maybe_unused]] explicit InterfaceNameConflicts(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::InterfaceNameConflicts; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Interface Signal Name conflicts with other signal name";
    }
    std::string name() const override { return "InterfaceNameConflicts"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Interface Signal Name conflicts with other signal name";
    }
};

REGISTER(InterfaceNameConflicts, InterfaceNameConflicts, TidyKind::Style)
