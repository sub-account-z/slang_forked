// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/parsing/TokenKind.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <map>
#include <set>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;
using slang::parsing::TokenKind;

namespace badimplicit_sm4 {

static void collectSignalEdges(const TimingControl& timing,
                               std::map<const Symbol*, std::set<EdgeKind>>& signalEdges) {
    switch (timing.kind) {
        case TimingControlKind::SignalEvent: {
            auto& event = timing.as<SignalEventControl>();
            if (event.edge == EdgeKind::None)
                return;

            if (auto* symbol = event.expr.getSymbolReference())
                signalEdges[symbol].insert(event.edge);
            return;
        }
        case TimingControlKind::EventList:
            for (auto* event : timing.as<EventListControl>().events)
                collectSignalEdges(*event, signalEdges);
            return;
        case TimingControlKind::RepeatedEvent:
            collectSignalEdges(timing.as<RepeatedEventControl>().event, signalEdges);
            return;
        default:
            return;
    }
}

static bool hasMixedEdgesOnSameSignal(const TimingControl& timing) {
    std::map<const Symbol*, std::set<EdgeKind>> signalEdges;
    collectSignalEdges(timing, signalEdges);

    for (auto& [symbol, edges] : signalEdges) {
        if (edges.count(EdgeKind::PosEdge) && edges.count(EdgeKind::NegEdge))
            return true;
    }

    return false;
}

static std::optional<std::string_view> getIdentifierName(const syntax::ExpressionSyntax& expr) {
    if (expr.kind == SyntaxKind::IdentifierName)
        return expr.as<IdentifierNameSyntax>().identifier.valueText();

    return std::nullopt;
}

struct MixedEdgeSyntaxVisitor : public SyntaxVisitor<MixedEdgeSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const TimingControlStatementSyntax& syntax) {
        inspectTimingControl(*syntax.timingControl);
        if (!location)
            visitDefault(syntax);
    }

private:
    void inspectTimingControl(const TimingControlSyntax& syntax) {
        if (location)
            return;

        switch (syntax.kind) {
            case SyntaxKind::EventControl:
                inspectEventExpression(*syntax.as<EventControlSyntax>().eventName);
                break;
            case SyntaxKind::EventControlWithExpression:
                inspectEventExpression(*syntax.as<EventControlWithExpressionSyntax>().expr);
                break;
            case SyntaxKind::RepeatedEventControl: {
                auto* eventControl = syntax.as<RepeatedEventControlSyntax>().eventControl;
                if (eventControl)
                    inspectTimingControl(*eventControl);
                break;
            }
            default:
                break;
        }
    }

    void inspectEventExpression(const SyntaxNode& expr) {
        if (location)
            return;

        std::map<std::string_view, std::set<TokenKind>> edges;
        collectEdges(expr, edges);
        for (auto& [name, kinds] : edges) {
            if (kinds.count(TokenKind::PosEdgeKeyword) && kinds.count(TokenKind::NegEdgeKeyword)) {
                location = expr.sourceRange().start();
                return;
            }
        }
    }

    void collectEdges(const SyntaxNode& expr, std::map<std::string_view, std::set<TokenKind>>& edges) {
        switch (expr.kind) {
            case SyntaxKind::SignalEventExpression: {
                auto& event = expr.as<SignalEventExpressionSyntax>();
                if (auto name = getIdentifierName(*event.expr))
                    edges[*name].insert(event.edge.kind);
                break;
            }
            case SyntaxKind::BinaryEventExpression: {
                auto& binary = expr.as<BinaryEventExpressionSyntax>();
                collectEdges(*binary.left, edges);
                collectEdges(*binary.right, edges);
                break;
            }
            case SyntaxKind::ParenthesizedEventExpression:
                collectEdges(*expr.as<ParenthesizedEventExpressionSyntax>().expr, edges);
                break;
            default:
                break;
        }
    }
};

static void reportMixedEdges(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::BadimplicitSM4, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;

        bool reported = false;
        symbol.visitStmts(makeVisitor([&](auto&, const TimedStatement& stmt) {
            if (!reported && hasMixedEdgesOnSameSignal(stmt.timing)) {
                reportMixedEdges(diags, stmt.timing.sourceRange.start());
                reported = true;
            }
        }));

        if (!reported) {
            if (auto* syntax = symbol.getSyntax()) {
                MixedEdgeSyntaxVisitor visitor;
                syntax->visit(visitor);
                if (visitor.location)
                    reportMixedEdges(diags, *visitor.location);
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace badimplicit_sm4

using namespace badimplicit_sm4;

class BadimplicitSM4 : public TidyCheck {
public:
    [[maybe_unused]] explicit BadimplicitSM4(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::BadimplicitSM4; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies the non-synthesizable implicit sequential logic where event control expressions have m...";
    }
    std::string name() const override { return "BadimplicitSM4"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies the non-synthesizable implicit sequential logic where event control expressions have m...";
    }
};

REGISTER(BadimplicitSM4, BadimplicitSM4, TidyKind::Synthesis)
