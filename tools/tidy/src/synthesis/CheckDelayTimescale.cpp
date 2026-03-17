// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace check_delay_timescale {

static bool hasTimescaleDirective(const syntax::SyntaxNode& root) {
    for (auto it = root.tokens_begin(); it != root.tokens_end(); ++it) {
        for (const auto& trivia : it->trivia()) {
            if (trivia.kind != parsing::TriviaKind::Directive)
                continue;

            auto* syntax = trivia.syntax();
            if (syntax && syntax->kind == syntax::SyntaxKind::TimeScaleDirective)
                return true;
        }
    }

    return false;
}

struct DelayVisitor : TidyVisitor, ASTVisitor<DelayVisitor, true, true, false, true> {
    explicit DelayVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    bool hasTimescale = false;

    void checkDelay(const TimingControl* delay, SourceLocation location) {
        if (!delay || hasTimescale)
            return;

        if (delay->kind == TimingControlKind::Delay || delay->kind == TimingControlKind::Delay3)
            diags.add(diag::CheckDelayTimescale, location);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        checkDelay(symbol.getDelay(), symbol.location);
    }

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        checkDelay(symbol.getDelay(), symbol.location);
    }

    void handle(const TimedStatement& statement) {
        if (!hasTimescale && (statement.timing.kind == TimingControlKind::Delay ||
                              statement.timing.kind == TimingControlKind::Delay3)) {
            diags.add(diag::CheckDelayTimescale, statement.sourceRange.start());
        }
        visitDefault(statement);
    }
};

} // namespace check_delay_timescale

using namespace check_delay_timescale;

class CheckDelayTimescale : public TidyCheck {
public:
    [[maybe_unused]] explicit CheckDelayTimescale(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        DelayVisitor visitor(diagnostics);
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (check_delay_timescale::hasTimescaleDirective(tree->root())) {
                visitor.hasTimescale = true;
                break;
            }
        }

        root.visit(visitor);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::CheckDelayTimescale; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Delay used without timescale compiler directive";
    }
    std::string name() const override { return "CheckDelayTimescale"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Delay used without timescale compiler directive";
    }
};

REGISTER(CheckDelayTimescale, CheckDelayTimescale, TidyKind::Synthesis)
