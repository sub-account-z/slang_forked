// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include <algorithm>

using namespace slang;
using namespace slang::ast;

namespace starc022222b_suspicious_sensitivity_list {

struct CollectIdentifiers : public ASTVisitor<CollectIdentifiers, true, true, false, true> {
    void handle(const NamedValueExpression& expression) {
        if (auto* symbol = expression.getSymbolReference())
            names.push_back(symbol->name);
    }
    std::vector<std::string_view> names;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& block) {
        NEEDS_SKIP_SYMBOL(block)
        if (block.procedureKind != ProceduralBlockKind::Always &&
            block.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;

        auto& body = block.getBody();
        if (body.kind != StatementKind::Timed)
            return;

        auto& timed = body.as<TimedStatement>();

        // Collect signal events from the sensitivity list
        std::vector<const SignalEventControl*> events;
        if (timed.timing.kind == TimingControlKind::SignalEvent) {
            events.push_back(&timed.timing.as<SignalEventControl>());
        }
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events) {
                if (ev->kind == TimingControlKind::SignalEvent)
                    events.push_back(&ev->as<SignalEventControl>());
            }
        }

        if (events.empty())
            return;

        // Check 1: Mix of edge-triggered and non-edge-triggered signals
        bool hasEdge = false;
        bool hasNoEdge = false;
        for (auto* ev : events) {
            if (ev->edge == EdgeKind::None)
                hasNoEdge = true;
            else
                hasEdge = true;
        }
        if (hasEdge && hasNoEdge) {
            diags.add(diag::STARC022222bSuspiciousSensitivityList, block.location);
            return;
        }

        // Check 2: Unused signals in sensitivity list (only for non-edge always blocks)
        if (!hasEdge) {
            // Collect identifiers used in the body statement
            CollectIdentifiers bodyVisitor;
            timed.stmt.visit(bodyVisitor);

            // Collect identifiers from the sensitivity list
            for (auto* ev : events) {
                if (auto* sym = ev->expr.getSymbolReference()) {
                    auto name = sym->name;
                    bool used = std::any_of(bodyVisitor.names.begin(),
                                            bodyVisitor.names.end(),
                                            [&](std::string_view n) { return n == name; });
                    if (!used) {
                        diags.add(diag::STARC022222bSuspiciousSensitivityList, block.location);
                        return;
                    }
                }
            }
        }
    }
};

} // namespace starc022222b_suspicious_sensitivity_list

using namespace starc022222b_suspicious_sensitivity_list;

class STARC022222bSuspiciousSensitivityList : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022222bSuspiciousSensitivityList(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022222bSuspiciousSensitivityList; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not define constants in the sensitivity list";
    }
    std::string name() const override { return "STARC022222bSuspiciousSensitivityList"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not define constants in the sensitivity list";
    }
};

REGISTER(STARC022222bSuspiciousSensitivityList, STARC022222bSuspiciousSensitivityList, TidyKind::Synthesis)
