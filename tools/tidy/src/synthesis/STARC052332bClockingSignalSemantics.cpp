// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "SharedClockingSignalSemantics.h"
#include "TidyDiags.h"

using namespace slang;
using namespace slang::ast;

class STARC052332bClockingSignalSemantics : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC052332bClockingSignalSemantics(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        tidy::MultipleClockEdgesVisitor visitor(diagnostics,
                                                diag::STARC052332bClockingSignalSemantics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC052332bClockingSignalSemantics; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not describe multiple clock edges in a single process/always block for the same edge of a sing...";
    }
    std::string name() const override { return "STARC052332bClockingSignalSemantics"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not describe multiple clock edges in a single process/always block for the same edge of a sing...";
    }
};

REGISTER(STARC052332bClockingSignalSemantics, STARC052332bClockingSignalSemantics, TidyKind::Synthesis)
