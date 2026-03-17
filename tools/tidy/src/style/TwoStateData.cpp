// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace two_state_data {

static void reportTwoStateSignal(Diagnostics& diags, SourceLocation location, std::string_view name) {
    diags.add(diag::TwoStateData, location) << name;
}

static bool isCompilerGenerated(const VariableSymbol& symbol) {
    return (symbol.flags & VariableFlags::CompilerGenerated) != VariableFlags::None;
}

static bool isTwoStateSignalType(const Type& type) {
    const Type& canonical = type.getCanonicalType();
    return canonical.isIntegral() && !canonical.isFourState();
}

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.kind != SymbolKind::Variable || isCompilerGenerated(symbol))
            return;

        if (isTwoStateSignalType(symbol.getType()))
            reportTwoStateSignal(diags, symbol.location, symbol.name);
    }

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isTwoStateSignalType(symbol.getType()))
            reportTwoStateSignal(diags, symbol.location, symbol.name);
    }
};

} // namespace two_state_data

using namespace two_state_data;

class TwoStateData final : public TidyCheck {
public:
    explicit TwoStateData(TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::TwoStateData; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "two-state data type signal '{}' should be avoided in RTL";
    }

    std::string name() const override { return "TwoStateData"; }

    std::string description() const override {
        return R"(Reject two-state data type signals in RTL declarations.

Examples:
1. violation: bit ready;
2. violation: int count;
3. violation: bit [3:0] state;
4. pass: logic ready;
5. pass: logic [3:0] state;)";
    }

    std::string shortDescription() const override {
        return "Rejects two-state data type signals in RTL declarations";
    }
};

REGISTER(TwoStateData, TwoStateData, TidyKind::Style)