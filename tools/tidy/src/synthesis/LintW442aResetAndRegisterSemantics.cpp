// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w442a_reset_and_register_semantics {

static const ConditionalStatement* getTopConditional(const Statement& stmt) {
    if (stmt.kind == StatementKind::Conditional)
        return &stmt.as<ConditionalStatement>();
    if (stmt.kind == StatementKind::Block)
        return getTopConditional(stmt.as<BlockStatement>().body);
    return nullptr;
}

static bool hasAsyncResetEvent(const TimedStatement& timed) {
    if (timed.timing.kind != TimingControlKind::EventList)
        return false;

    size_t edgeEventCount = 0;
    for (auto* event : timed.timing.as<EventListControl>().events) {
        if (event->kind == TimingControlKind::SignalEvent &&
            event->as<SignalEventControl>().edge != EdgeKind::None) {
            edgeEventCount++;
        }
    }

    return edgeEventCount >= 2;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();
        if (!hasAsyncResetEvent(timed))
            return;

        auto* conditional = getTopConditional(timed.stmt);
        if (!conditional)
            diags.add(diag::LintW442aResetAndRegisterSemantics, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w442a_reset_and_register_semantics

using namespace lint_w442a_reset_and_register_semantics;

class LintW442aResetAndRegisterSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW442aResetAndRegisterSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW442aResetAndRegisterSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that for unsynthesizable reset sequence, first statement in the block must be an if statement";
    }
    std::string name() const override { return "LintW442aResetAndRegisterSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that for unsynthesizable reset sequence, first statement in the block must be an if statement";
    }
};

REGISTER(LintW442aResetAndRegisterSemantics, LintW442aResetAndRegisterSemantics, TidyKind::Synthesis)
