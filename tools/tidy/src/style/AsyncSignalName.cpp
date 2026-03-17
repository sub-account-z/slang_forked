// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace async_signal_name {

static bool hasAsyncSuffix(std::string_view name) {
    return name.ends_with("_a") || name.ends_with("_async");
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (timed.timing.kind != TimingControlKind::EventList)
            return;

        bool sawClockEdge = false;
        for (auto* item : timed.timing.as<EventListControl>().events) {
            if (item->kind != TimingControlKind::SignalEvent)
                continue;

            auto& event = item->as<SignalEventControl>();
            if (event.edge == EdgeKind::PosEdge && !sawClockEdge) {
                sawClockEdge = true;
                continue;
            }

            if (auto* ref = event.expr.getSymbolReference(); ref && !hasAsyncSuffix(ref->name)) {
                diags.add(diag::AsyncSignalName, event.expr.sourceRange.start());
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace async_signal_name

using namespace async_signal_name;

class AsyncSignalName : public TidyCheck {
public:
    [[maybe_unused]] explicit AsyncSignalName(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::AsyncSignalName; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Asynchronous signals do not follow naming convention";
    }
    std::string name() const override { return "AsyncSignalName"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Asynchronous signals do not follow naming convention";
    }
};

REGISTER(AsyncSignalName, AsyncSignalName, TidyKind::Style)
