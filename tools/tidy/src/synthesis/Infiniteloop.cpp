// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/LoopStatements.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace infiniteloop {

static void reportInfiniteLoopPattern(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::Infiniteloop, location);
}

static bool containsBreak(const Statement& stmt) {
    bool found = false;
    stmt.visit(makeVisitor([&](auto&, const BreakStatement&) { found = true; }));
    return found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const WhileLoopStatement& stmt) {
        if (!containsBreak(stmt.body))
            reportInfiniteLoopPattern(diags, stmt.sourceRange.start());
    }

    void handle(const ForeverLoopStatement& stmt) {
        if (!containsBreak(stmt.body))
            reportInfiniteLoopPattern(diags, stmt.sourceRange.start());
    }
};

} // namespace infiniteloop

using namespace infiniteloop;

class Infiniteloop : public TidyCheck {
public:
    [[maybe_unused]] explicit Infiniteloop(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::Infiniteloop; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "While/forever loop has no break control";
    }
    std::string name() const override { return "Infiniteloop"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "While/forever loop has no break control";
    }
};

REGISTER(Infiniteloop, Infiniteloop, TidyKind::Synthesis)
