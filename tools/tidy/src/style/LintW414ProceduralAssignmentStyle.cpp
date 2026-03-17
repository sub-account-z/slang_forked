// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w414_procedural_assignment_style {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always)
            return;
        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed) {
            if (body.bad()) {
                if (auto* syntax = symbol.getSyntax()) {
                    auto txt = syntax->toString();
                    if (txt.find("posedge") == std::string::npos &&
                        txt.find("negedge") == std::string::npos &&
                        txt.find("<=") != std::string::npos)
                        diags.add(diag::LintW414ProceduralAssignmentStyle, symbol.location);
                }
            }
            return;
        }

        auto& timed = body.as<TimedStatement>();
        // Check if this is a level-sensitive (combinational) always block
        bool hasEdge = false;
        std::vector<const SignalEventControl*> events;
        if (timed.timing.kind == TimingControlKind::SignalEvent)
            events.push_back(&timed.timing.as<SignalEventControl>());
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events)
                if (ev->kind == TimingControlKind::SignalEvent)
                    events.push_back(&ev->as<SignalEventControl>());
        }
        for (auto* ev : events)
            if (ev->edge != EdgeKind::None)
                hasEdge = true;
        if (hasEdge)
            return;
        // Level-sensitive always block — check for nonblocking assignments
        struct NBFinder : public ASTVisitor<NBFinder, true, true> {
            bool found = false;
            void handle(const AssignmentExpression& expr) {
                if (expr.isNonBlocking())
                    found = true;
                visitDefault(expr);
            }
        };
        NBFinder nb;
        timed.stmt.visit(nb);
        if (nb.found)
            diags.add(diag::LintW414ProceduralAssignmentStyle, symbol.location);
    }
};

} // namespace lint_w414_procedural_assignment_style

using namespace lint_w414_procedural_assignment_style;

class LintW414ProceduralAssignmentStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW414ProceduralAssignmentStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW414ProceduralAssignmentStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports nonblocking assignment in a combinational block";
    }
    std::string name() const override { return "LintW414ProceduralAssignmentStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports nonblocking assignment in a combinational block";
    }
};

REGISTER(LintW414ProceduralAssignmentStyle, LintW414ProceduralAssignmentStyle, TidyKind::Style)
