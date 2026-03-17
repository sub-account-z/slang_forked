// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/CallExpression.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w428_l_task_in_sequential_always {

static bool hasEdgeSensitiveEvent(const Statement& stmt) {
    auto* timed = stmt.as_if<TimedStatement>();
    if (!timed)
        return false;

    if (timed->timing.kind == TimingControlKind::SignalEvent)
        return timed->timing.as<SignalEventControl>().edge != EdgeKind::None;

    if (timed->timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed->timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                return true;
            }
        }
    }

    return false;
}

struct TaskCallVisitor : ASTVisitor<TaskCallVisitor, true, true, false, true> {
    bool hasTaskCall = false;

    void handle(const CallExpression& expr) {
        if (!expr.isSystemCall() && expr.getSubroutineKind() == SubroutineKind::Task)
            hasTaskCall = true;

        visitDefault(expr);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = symbol.getBody();
        if (!hasEdgeSensitiveEvent(body))
            return;

        const Statement* stmt = &body;
        if (body.kind == StatementKind::Timed)
            stmt = &body.as<TimedStatement>().stmt;

        TaskCallVisitor visitor;
        stmt->visit(visitor);
        if (visitor.hasTaskCall)
            diags.add(diag::LintW428LTaskInSequentialAlways, symbol.location);
    }
};

} // namespace lint_w428_l_task_in_sequential_always

using namespace lint_w428_l_task_in_sequential_always;

class LintW428LTaskInSequentialAlways : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW428LTaskInSequentialAlways(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW428LTaskInSequentialAlways; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Task should not be called inside a sequential always block";
    }
    std::string name() const override { return "LintW428LTaskInSequentialAlways"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Task should not be called inside a sequential always block";
    }
};

REGISTER(LintW428LTaskInSequentialAlways, LintW428LTaskInSequentialAlways,
         TidyKind::Synthesis)
