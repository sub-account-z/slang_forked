// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace disallow_case_z {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, false, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.condition == CaseStatementCondition::WildcardJustZ)
            diags.add(diag::DisallowCaseZ, stmt.sourceRange.start());
    }
};

} // namespace disallow_case_z

using namespace disallow_case_z;

class DisallowCaseZ : public TidyCheck {
public:
    [[maybe_unused]] explicit DisallowCaseZ(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DisallowCaseZ; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use casez constructs in the design";
    }
    std::string name() const override { return "DisallowCaseZ"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use casez constructs in the design";
    }
};

REGISTER(DisallowCaseZ, DisallowCaseZ, TidyKind::Synthesis)
