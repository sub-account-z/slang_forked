// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace default_state {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (!stmt.defaultCase)
            diags.add(diag::DefaultState, stmt.sourceRange.start());
    }
};

} // namespace default_state

using namespace default_state;

class DefaultState : public TidyCheck {
public:
    [[maybe_unused]] explicit DefaultState(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DefaultState; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Finite-state machine does not have a defined default state";
    }
    std::string name() const override { return "DefaultState"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Finite-state machine does not have a defined default state";
    }
};

REGISTER(DefaultState, DefaultState, TidyKind::Synthesis)
