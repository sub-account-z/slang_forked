// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/Statement.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace badimplicit_sm2 {

static void reportMixedTimedEdges(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::BadimplicitSM2, location);
}

static void collectTimedEdges(const Statement& stmt, std::vector<EdgeKind>& edges) {
    stmt.visit(makeVisitor([&](auto&, const TimedStatement& timed) {
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            auto edge = timed.timing.as<SignalEventControl>().edge;
            if (edge != EdgeKind::None)
                edges.push_back(edge);
        }
    }));
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        std::vector<EdgeKind> edges;
        collectTimedEdges(symbol.getBody(), edges);
        if (edges.size() < 2)
            return;

        auto first = edges.front();
        for (auto edge : edges) {
            if (edge != first) {
                reportMixedTimedEdges(diags, symbol.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace badimplicit_sm2

using namespace badimplicit_sm2;

class BadimplicitSM2 : public TidyCheck {
public:
    [[maybe_unused]] explicit BadimplicitSM2(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::BadimplicitSM2; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the implicit sequential logic in a non-synthesizable modeling style where states are n...";
    }
    std::string name() const override { return "BadimplicitSM2"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the implicit sequential logic in a non-synthesizable modeling style where states are n...";
    }
};

REGISTER(BadimplicitSM2, BadimplicitSM2, TidyKind::Synthesis)
