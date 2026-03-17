// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w442a_l_async_always_first_if {

static bool isAsyncAlways(const ProceduralBlockSymbol& symbol) {
    if (symbol.procedureKind != ProceduralBlockKind::Always &&
        symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
        symbol.getBody().kind != StatementKind::Timed) {
        return false;
    }

    auto& timed = symbol.getBody().as<TimedStatement>();
    int edgeEvents = 0;
    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        edgeEvents = timed.timing.as<SignalEventControl>().edge != EdgeKind::None ? 1 : 0;
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* event : timed.timing.as<EventListControl>().events) {
            if (event->kind == TimingControlKind::SignalEvent &&
                event->as<SignalEventControl>().edge != EdgeKind::None) {
                edgeEvents++;
            }
        }
    }

    return edgeEvents >= 2;
}

static const Statement* getFirstExecutableStatement(const Statement& stmt) {
    if (stmt.kind == StatementKind::Timed)
        return getFirstExecutableStatement(stmt.as<TimedStatement>().stmt);

    if (stmt.kind == StatementKind::Block) {
        auto& block = stmt.as<BlockStatement>();
        if (block.body.kind == StatementKind::List) {
            for (auto* item : block.body.as<StatementList>().list) {
                if (item)
                    return getFirstExecutableStatement(*item);
            }
            return nullptr;
        }

        return getFirstExecutableStatement(block.body);
    }

    return &stmt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isAsyncAlways(symbol))
            return;

        auto& timed = symbol.getBody().as<TimedStatement>();
        auto* firstStmt = getFirstExecutableStatement(timed.stmt);
        if (firstStmt && firstStmt->kind != StatementKind::Conditional)
            diags.add(diag::LintW442aLAsyncAlwaysFirstIf, firstStmt->sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w442a_l_async_always_first_if

using namespace lint_w442a_l_async_always_first_if;

class LintW442aLAsyncAlwaysFirstIf : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW442aLAsyncAlwaysFirstIf(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW442aLAsyncAlwaysFirstIf; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "First statement in an asynchronous always block should be an `if` statement";
    }
    std::string name() const override { return "LintW442aLAsyncAlwaysFirstIf"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "First statement in an asynchronous always block should be an `if` statement";
    }
};

REGISTER(LintW442aLAsyncAlwaysFirstIf, LintW442aLAsyncAlwaysFirstIf, TidyKind::Synthesis)
