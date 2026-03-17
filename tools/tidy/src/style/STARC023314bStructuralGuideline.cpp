// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc023314b_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysFF ||
            symbol.getBody().kind != StatementKind::Timed) {
            return;
        }

        auto& timed = symbol.getBody().as<TimedStatement>();
        bool hasAsyncControl = false;
        if (timed.timing.kind == TimingControlKind::EventList) {
            size_t edgeCount = 0;
            for (auto* event : timed.timing.as<EventListControl>().events) {
                if (event->kind == TimingControlKind::SignalEvent) {
                    auto edge = event->as<SignalEventControl>().edge;
                    if (edge == EdgeKind::PosEdge || edge == EdgeKind::NegEdge)
                        edgeCount++;
                }
            }
            hasAsyncControl = edgeCount >= 2;
        }

        if (!hasAsyncControl)
            diags.add(diag::STARC023314bStructuralGuideline, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc023314b_structural_guideline

using namespace starc023314b_structural_guideline;

class STARC023314bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023314bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023314bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Sequential always_ff blocks should include an asynchronous set or reset control";
    }
    std::string name() const override { return "STARC023314bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects always_ff event controls that omit asynchronous set or reset edges";
    }
};

REGISTER(STARC023314bStructuralGuideline, STARC023314bStructuralGuideline, TidyKind::Style)
