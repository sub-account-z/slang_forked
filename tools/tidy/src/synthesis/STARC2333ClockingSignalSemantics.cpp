// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "SharedClockingSignalSemantics.h"
#include "TidyDiags.h"

using namespace slang;
using namespace slang::ast;

class STARC2333ClockingSignalSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC2333ClockingSignalSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        tidy::MultipleClockEdgesVisitor visitor(diagnostics, diag::STARC2333ClockingSignalSemantics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC2333ClockingSignalSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not describe multiple clock edges in a single process/always block for the same edge of a sing...";
    }
    std::string name() const override { return "STARC2333ClockingSignalSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not describe multiple clock edges in a single process/always block for the same edge of a sing...";
    }
};

REGISTER(STARC2333ClockingSignalSemantics, STARC2333ClockingSignalSemantics, TidyKind::Synthesis)
