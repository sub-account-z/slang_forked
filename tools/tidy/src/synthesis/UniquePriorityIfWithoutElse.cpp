// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace unique_priority_if_without_else {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ConditionalStatement& stmt) {
        if (stmt.check != UniquePriorityCheck::None && !stmt.ifFalse)
            diags.add(diag::UniquePriorityIfWithoutElse, stmt.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace unique_priority_if_without_else

using namespace unique_priority_if_without_else;

class UniquePriorityIfWithoutElse : public TidyCheck {
public:
    [[maybe_unused]] explicit UniquePriorityIfWithoutElse(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::UniquePriorityIfWithoutElse; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Require else branches on unique or priority if statements";
    }
    std::string name() const override { return "UniquePriorityIfWithoutElse"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Require else branches on unique or priority if statements";
    }
};

REGISTER(UniquePriorityIfWithoutElse, UniquePriorityIfWithoutElse, TidyKind::Synthesis)
