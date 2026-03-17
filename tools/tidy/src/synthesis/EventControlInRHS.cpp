// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace event_control_in_rhs {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        if (expr.timingControl)
            diags.add(diag::EventControlInRHS, expr.timingControl->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace event_control_in_rhs

using namespace event_control_in_rhs;

class EventControlInRHS : public TidyCheck {
public:
    [[maybe_unused]] explicit EventControlInRHS(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::EventControlInRHS; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "RHS of assignment statement has a event control";
    }
    std::string name() const override { return "EventControlInRHS"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "RHS of assignment statement has a event control";
    }
};

REGISTER(EventControlInRHS, EventControlInRHS, TidyKind::Synthesis)
