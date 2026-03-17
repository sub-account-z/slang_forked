// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace automatic_function_task {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto definitionKind = symbol.getDefinition().definitionKind;
        if (definitionKind != DefinitionKind::Module && definitionKind != DefinitionKind::Interface)
            return;

        for (auto& member : symbol.membersOfType<SubroutineSymbol>()) {
            if (member.defaultLifetime != VariableLifetime::Automatic)
                diags.add(diag::AutomaticFunctionTask, member.location);
        }
    }

};

} // namespace automatic_function_task

using namespace automatic_function_task;

class AutomaticFunctionTask : public TidyCheck {
public:
    [[maybe_unused]] explicit AutomaticFunctionTask(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::AutomaticFunctionTask; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Use automatic functions/tasks in modules and interfaces";
    }
    std::string name() const override { return "AutomaticFunctionTask"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Use automatic functions/tasks in modules and interfaces";
    }
};

REGISTER(AutomaticFunctionTask, AutomaticFunctionTask, TidyKind::Synthesis)
