// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/CallExpression.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w429_task_in_sequential_block {

static bool hasEdgeSensitiveEvent(const TimingControl& timing) {
    if (timing.kind == TimingControlKind::SignalEvent)
        return timing.as<SignalEventControl>().edge != EdgeKind::None;

    if (timing.kind == TimingControlKind::EventList) {
        for (auto* event : timing.as<EventListControl>().events) {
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
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF) {
            return;
        }

        bool sequential = symbol.procedureKind == ProceduralBlockKind::AlwaysFF;
        const Statement* stmt = &symbol.getBody();

        if (symbol.getBody().kind == StatementKind::Timed) {
            auto& timed = symbol.getBody().as<TimedStatement>();
            sequential |= hasEdgeSensitiveEvent(timed.timing);
            stmt = &timed.stmt;
        }

        if (!sequential)
            return;

        TaskCallVisitor visitor;
        stmt->visit(visitor);
        if (visitor.hasTaskCall)
            diags.add(diag::LintW429TaskInSequentialBlock, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w429_task_in_sequential_block

using namespace lint_w429_task_in_sequential_block;

class LintW429TaskInSequentialBlock : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW429TaskInSequentialBlock(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW429TaskInSequentialBlock; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Task called in a sequential block"; }
    std::string name() const override { return "LintW429TaskInSequentialBlock"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Task called in a sequential block"; }
};

REGISTER(LintW429TaskInSequentialBlock, LintW429TaskInSequentialBlock, TidyKind::Synthesis)
